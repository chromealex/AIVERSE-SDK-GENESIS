#pragma once
// A minimal TCP link for the socket demo (NetPlay.cpp): length-prefixed frames over one
// connection, non-blocking receive, POSIX sockets or Winsock. Loopback or LAN only; no
// encryption, no NAT traversal. A game would use its own transport (relay, Steam, WebRTC).
#include <cstdint>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
// windows.h macros that clash with ordinary names in the GENESIS headers.
#undef near
#undef far
#undef small
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace aiverse::genesis::netplay {

#ifdef _WIN32
using Socket=SOCKET;
inline constexpr Socket kNoSocket=INVALID_SOCKET;
inline void closeSocket(Socket s) { closesocket(s); }
inline int pollSockets(WSAPOLLFD* f,unsigned n,int ms) { return WSAPoll(f,n,ms); }
using PollFd=WSAPOLLFD;
struct NetInit { NetInit() { WSADATA d; if (WSAStartup(MAKEWORD(2,2),&d)!=0) throw std::runtime_error("net: WSAStartup failed"); } ~NetInit() { WSACleanup(); } };
#else
using Socket=int;
inline constexpr Socket kNoSocket=-1;
inline void closeSocket(Socket s) { ::close(s); }
inline int pollSockets(pollfd* f,unsigned n,int ms) { return ::poll(f,nfds_t(n),ms); }
using PollFd=pollfd;
struct NetInit {};
#endif

using Bytes=std::vector<std::uint8_t>;
#ifdef MSG_NOSIGNAL
inline constexpr int kSendFlags=MSG_NOSIGNAL;   // Linux: a closed peer is an error, not SIGPIPE
#else
inline constexpr int kSendFlags=0;
#endif

// The largest frame a peer may send: a world snapshot is under 1 MB, this leaves room to grow.
inline constexpr std::uint32_t kMaxFrame=64u<<20;

class Link {
public:
    Link() : open_(false) {}
    explicit Link(Socket s) : s_(s) {
        int one=1;
        setsockopt(s_,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<const char*>(&one),sizeof one);
#ifdef SO_NOSIGPIPE
        setsockopt(s_,SOL_SOCKET,SO_NOSIGPIPE,&one,sizeof one);   // Apple: a closed peer is an error, not SIGPIPE
#endif
    }
    Link(const Link&)=delete;
    Link& operator=(const Link&)=delete;
    Link(Link&& o) noexcept : s_(o.s_), in_(std::move(o.in_)), open_(o.open_) { o.s_=kNoSocket; }
    Link& operator=(Link&& o) noexcept {
        if (this!=&o) { if (s_!=kNoSocket) closeSocket(s_); s_=o.s_; in_=std::move(o.in_); open_=o.open_; o.s_=kNoSocket; }
        return *this;
    }
    ~Link() { if (s_!=kNoSocket) closeSocket(s_); }

    // Connect to a listening peer on 127.0.0.1 (or another IPv4 address).
    static Link connect(const std::string& host,int port) {
        Socket s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        if (s==kNoSocket) throw std::runtime_error("net: socket failed");
        sockaddr_in a{};
        a.sin_family=AF_INET; a.sin_port=htons(std::uint16_t(port));
        if (inet_pton(AF_INET,host.c_str(),&a.sin_addr)!=1) { closeSocket(s); throw std::runtime_error("net: bad address "+host); }
        if (::connect(s,reinterpret_cast<sockaddr*>(&a),sizeof a)!=0) { closeSocket(s); throw std::runtime_error("net: connect failed"); }
        return Link(s);
    }

    bool open() const { return open_; }
    // Done sending: the peer reads everything sent so far, then end of stream. Wait for its
    // close with receive() before exiting, so no reset can drop data still in flight.
    void finishSending() {
#ifdef _WIN32
        shutdown(s_,SD_SEND);
#else
        shutdown(s_,SHUT_WR);
#endif
    }

    void send(const Bytes& b) {
        Bytes f(4+b.size());
        const auto n=std::uint32_t(b.size());
        for (int i=0;i<4;++i) f[std::size_t(i)]=std::uint8_t(n>>(8*i));
        std::memcpy(f.data()+4,b.data(),b.size());
        sendRaw(f);
    }
    // Bytes as they are, without the length in front (tests of a broken peer).
    void sendRaw(const Bytes& f) {
        std::size_t at=0;
        while (at<f.size()) {
            const auto k=::send(s_,reinterpret_cast<const char*>(f.data()+at),int(f.size()-at),kSendFlags);
            if (k<=0) { open_=false; return; }
            at+=std::size_t(k);
        }
    }
    // Frames that arrived; waits up to `ms` for the first byte.
    std::vector<Bytes> receive(int ms=0) {
        std::vector<Bytes> out;
        PollFd p{};
        p.fd=s_; p.events=POLLIN;
        while (open_ && pollSockets(&p,1,ms)>0 && (p.revents&(POLLIN|POLLHUP|POLLERR))) {
            char buf[65536];
            const auto k=::recv(s_,buf,int(sizeof buf),0);
            if (k<=0) { open_=false; break; }
            in_.insert(in_.end(),buf,buf+k);
            ms=0;
        }
        std::size_t at=0;
        while (in_.size()-at>=4) {
            std::uint32_t n=0;
            for (int i=0;i<4;++i) n|=std::uint32_t(in_[at+std::size_t(i)])<<(8*i);
            if (n>kMaxFrame) { open_=false; in_.clear(); return out; }   // not our protocol: hang up
            if (in_.size()-at-4<n) break;
            out.emplace_back(in_.begin()+std::ptrdiff_t(at+4),in_.begin()+std::ptrdiff_t(at+4+n));
            at+=4+n;
        }
        in_.erase(in_.begin(),in_.begin()+std::ptrdiff_t(at));
        return out;
    }

private:
    Socket s_=kNoSocket;
    Bytes in_;
    bool open_=true;
};

// A listening socket on 127.0.0.1; port 0 picks a free one (port()).
class Listener {
public:
    explicit Listener(int port=0) {
        s_=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        if (s_==kNoSocket) throw std::runtime_error("net: socket failed");
        int one=1;
        setsockopt(s_,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&one),sizeof one);
        sockaddr_in a{};
        a.sin_family=AF_INET; a.sin_port=htons(std::uint16_t(port)); a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        if (bind(s_,reinterpret_cast<sockaddr*>(&a),sizeof a)!=0 || listen(s_,8)!=0) throw std::runtime_error("net: bind/listen failed");
        socklen_t len=sizeof a;
        getsockname(s_,reinterpret_cast<sockaddr*>(&a),&len);
        port_=ntohs(a.sin_port);
    }
    Listener(const Listener&)=delete;
    Listener& operator=(const Listener&)=delete;
    ~Listener() { if (s_!=kNoSocket) closeSocket(s_); }
    int port() const { return port_; }
    // A client that is already waiting, or none after `ms`.
    std::optional<Link> tryAccept(int ms=0) {
        PollFd p{};
        p.fd=s_; p.events=POLLIN;
        if (pollSockets(&p,1,ms)>0 && (p.revents&POLLIN)) return accept();
        return std::nullopt;
    }
    Link accept() {
        const Socket c=::accept(s_,nullptr,nullptr);
        if (c==kNoSocket) throw std::runtime_error("net: accept failed");
        return Link(c);
    }

private:
    Socket s_=kNoSocket;
    int port_=0;
};

} // namespace aiverse::genesis::netplay
