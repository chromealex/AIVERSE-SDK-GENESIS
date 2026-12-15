! Reads columns from stdin, prints per-band planetary albedo for ground albedo
! 0, 0.5, 1, clear and overcast, averaged over the sunlit hemisphere
! (insolation-weighted cos zenith, 4-point Gauss on (0,1) with weight 2 mu).
program sw_driver
  use parkind, only: im=>kind_im, rb=>kind_rb
  use rrtmg_sw_init, only: rrtmg_sw_ini
  use rrtmg_sw_rad, only: rrtmg_sw
  implicit none
  integer, parameter :: nb=14
  integer :: ncase, c, nlay, k, ia, ig, ib
  real(rb), allocatable :: play(:,:), plev(:,:), tlay(:,:), tlev(:,:), h2o(:,:), o3(:,:), co2(:,:), ch4(:,:), n2o(:,:), o2(:,:)
  real(rb), allocatable :: cldfr(:,:), taucld(:,:,:), ssacld(:,:,:), asmcld(:,:,:), fsfcld(:,:,:), cicewp(:,:), cliqwp(:,:), reice(:,:), reliq(:,:)
  real(rb), allocatable :: tauaer(:,:,:), ssaaer(:,:,:), asmaer(:,:,:), ecaer(:,:,:)
  real(rb), allocatable :: uf(:,:), df(:,:), hr(:,:), ufc(:,:), dfc(:,:), hrc(:,:)
  integer(im) :: icld, iaer, dyofyr, isolvar, inflg, iceflg, liqflg
  real(rb) :: scon, adjes
  real(rb) :: tsfc(1), alb(1), cz(1), bsv(nb), a(3), out(12,nb), mu(4), wt(4), x(4), w(4)
  a=(/0.0_rb,0.5_rb,1.0_rb/)
  x=(/0.0694318442_rb,0.3300094782_rb,0.6699905218_rb,0.9305681558_rb/)
  w=(/0.1739274226_rb,0.3260725774_rb,0.3260725774_rb,0.1739274226_rb/)
  mu=x; wt=w*2*x
  call rrtmg_sw_ini(1004.64_rb)
  read(*,*) ncase
  do c=1,ncase
    read(*,*) nlay
    allocate(play(1,nlay),plev(1,nlay+1),tlay(1,nlay),tlev(1,nlay+1),h2o(1,nlay),o3(1,nlay),co2(1,nlay),ch4(1,nlay),n2o(1,nlay),o2(1,nlay))
    allocate(cldfr(1,nlay),taucld(nb,1,nlay),ssacld(nb,1,nlay),asmcld(nb,1,nlay),fsfcld(nb,1,nlay),cicewp(1,nlay),cliqwp(1,nlay),reice(1,nlay),reliq(1,nlay))
    allocate(tauaer(1,nlay,nb),ssaaer(1,nlay,nb),asmaer(1,nlay,nb),ecaer(1,nlay,6))
    allocate(uf(1,nlay+1),df(1,nlay+1),hr(1,nlay),ufc(1,nlay+1),dfc(1,nlay+1),hrc(1,nlay))
    do k=1,nlay+1
      read(*,*) plev(1,k), tlev(1,k)
    end do
    do k=1,nlay
      read(*,*) play(1,k), tlay(1,k), h2o(1,k), o3(1,k), co2(1,k), o2(1,k), cldfr(1,k), cliqwp(1,k)
    end do
    read(*,*) tsfc(1)
    ch4=0; n2o=0; taucld=0; ssacld=0; asmcld=0; fsfcld=0; cicewp=0; reice=20; reliq=10
    tauaer=0; ssaaer=0; asmaer=0; ecaer=0
    out=0
    do ia=1,3
      alb(1)=a(ia)
      do ig=1,4
        cz(1)=mu(ig)
        do ib=1,nb
          bsv=0; bsv(ib)=1
          icld=2; iaer=0; dyofyr=0; isolvar=-1; inflg=2; iceflg=0; liqflg=1; scon=0; adjes=1
          call rrtmg_sw(1,nlay,icld,iaer,play,plev,tlay,tlev,tsfc,h2o,o3,co2,ch4,n2o,o2, &
               alb,alb,alb,alb,cz,adjes,dyofyr,scon,isolvar,inflg,iceflg,liqflg,cldfr, &
               taucld,ssacld,asmcld,fsfcld,cicewp,cliqwp,reice,reliq, &
               tauaer,ssaaer,asmaer,ecaer,uf,df,hr,ufc,dfc,hrc,bndsolvar=bsv)
          ! the band's solar irradiance (Kurucz, W/m2) on stderr for the first air
          if (c==1 .and. ia==1 .and. ig==4) write(0,'(i3,f12.5)') ib, dfc(1,nlay+1)/cz(1)
          if (dfc(1,nlay+1)>0) then
            out(ia,ib)=out(ia,ib)+wt(ig)*ufc(1,nlay+1)/dfc(1,nlay+1)
            out(3+ia,ib)=out(3+ia,ib)+wt(ig)*uf(1,nlay+1)/df(1,nlay+1)
            out(6+ia,ib)=out(6+ia,ib)+wt(ig)*dfc(1,1)/dfc(1,nlay+1)
            out(9+ia,ib)=out(9+ia,ib)+wt(ig)*df(1,1)/df(1,nlay+1)
          end if
        end do
      end do
    end do
    do ib=1,nb
      write(*,'(12es14.6)') out(:,ib)
    end do
    deallocate(play,plev,tlay,tlev,h2o,o3,co2,ch4,n2o,o2,cldfr,taucld,ssacld,asmcld,fsfcld,cicewp,cliqwp,reice,reliq,tauaer,ssaaer,asmaer,ecaer,uf,df,hr,ufc,dfc,hrc)
  end do
end program
