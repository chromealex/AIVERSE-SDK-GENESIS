// GENESIS in the page: the `exoplanet` method (src/ExoplanetReply.h) for the tab «Собрать свою систему», run in a worker (model.js).
//   genesis_ask('{"starTemperatureK":...}') -> the reply of docs/exoplanet.md, or {"error":"..."}
#include "ExoplanetReply.h"
#include <emscripten/emscripten.h>
#include <exception>
#include <string>

extern "C" EMSCRIPTEN_KEEPALIVE const char* genesis_ask(const char* request) {
    static std::string out;
    try { out=aiverse::genesis::exoplanet::reply::reply(request); }
    catch (const std::exception& e) {
        auto v=aiverse::plugins::json::Value::object();
        v.set("error",aiverse::plugins::json::Value::string(e.what()));
        out=aiverse::plugins::json::dump(v);
    }
    return out.c_str();
}
