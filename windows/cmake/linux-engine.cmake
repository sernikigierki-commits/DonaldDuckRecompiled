option(DPC_BUILD_LINUX_ENGINE "Rebuild119W Linux engine from recovered sources in isolated tree" OFF)
if(DPC_BUILD_LINUX_ENGINE)
 if(WIN32)
  message(FATAL_ERROR "FullWindows HLE/media/GPU integration is pending; use platform tests and liftedCOFF targets")
 endif()
 if(NOT DPC_BUILD_LIFTED)
  message(FATAL_ERROR "Linux engine requires DPC_BUILD_LIFTED")
 endif()
 find_package(PkgConfig REQUIRED)
 pkg_check_modules(MEDIA REQUIRED IMPORTED_TARGET sdl2 SDL2_ttf libavformat libavcodec libavutil libswscale libswresample libass egl gl)
 add_executable(DonaldRecompiledLinux
  "${REF}/pcrecomp/runtime/win32hle/advapi32.c"
  "${REF}/pcrecomp/runtime/win32hle/bink.c"
  "${REF}/analysis/step106-opengl/integration112c.lrzB65/d3d112c.c"
  "${REF}/analysis/step106-opengl/integration112h.E3CJd3/d3d_raster.step106b.c"
  "${REF}/analysis/step106-opengl/integration112c.lrzB65/ddraw112c.c"
  "${REF}/pcrecomp/runtime/win32hle/dinput.c"
  "${REF}/pcrecomp/runtime/win32hle/dsound.c"
  "${REF}/pcrecomp/runtime/win32hle/gdi32.c"
  "${REF}/pcrecomp/runtime/win32hle/gdidc.c"
  "${REF}/analysis/step119-install/audit119w-adf7254u/engine/path114g.c"
  "${REF}/pcrecomp/runtime/win32hle/host.c"
  "${REF}/analysis/step105-audio/integration105e7.4qsoFQ/host_lite.step105e7.c"
  "${REF}/pcrecomp/runtime/win32hle/kernel32.c"
  "${REF}/analysis/step99-save-load/kernel32_crt.step99.c"
  "${REF}/analysis/step103-localization/manual-rebuild/kernel32_ext.step103f.c"
  "${REF}/pcrecomp/runtime/win32hle/lz32.c"
  "${REF}/analysis/step105-audio/integration105e7.4qsoFQ/module.step105e7.c"
  "${REF}/pcrecomp/runtime/win32hle/mss.c"
  "${REF}/pcrecomp/runtime/win32hle/ole32.c"
  "${REF}/pcrecomp/runtime/win32hle/pe_loader.c"
  "${REF}/pcrecomp/runtime/win32hle/present.c"
  "${REF}/analysis/step119-install/audit119w-adf7254u/engine/screen114f.c"
  "${REF}/pcrecomp/runtime/win32hle/storage.c"
  "${REF}/analysis/step105-audio/integration105e17.CjIx8H/user32.step105e17.c"
  "${REF}/analysis/step105-audio/integration105e17.CjIx8H/winmm.step105e17.c"
  "${REF}/pcrecomp/runtime/win32hle/wsock32.c"
  "${REF}/analysis/step106-opengl/integration108c2.P4wrn9/timing108c2.c"
  "${REF}/analysis/step119-install/audit119w-adf7254u/engine/fmv114g.c"
  "${REF}/analysis/step101-save-discovery/source/launch.step101.c"
  "${REF}/build/donald_searchpath.c"
  "${REF}/build/donald_heap.c"
  "${REF}/build/donald_guest_probe.c"
  "${REF}/analysis/donald_cd.step30.c"
  "${REF}/analysis/donald_dynapi.step30.c"
  "${REF}/analysis/donald_transient.step33fixed.c"
  "${REF}/analysis/donald_crt.step34.c"
  "${REF}/analysis/donald_crt.step35.c"
  "${REF}/analysis/donald_crt.step36.c"
  "${REF}/analysis/donald_crt.step37.c"
  "${REF}/analysis/donald_crt.step38.c"
  "${REF}/analysis/step70-cipow/donald_crt.step70.c"
  "${REF}/analysis/step71-floor/donald_crt.step71.c"
  "${REF}/analysis/step72-ftol/donald_crt.step72.c"
  "${REF}/analysis/step101-save-discovery/source/donald_crt.step101.c"
  "${REF}/analysis/step119-install/audit119w-adf7254u/engine/menu115d.c"
  "${REF}/analysis/step106-opengl/integration108c1.AD7ZhW/resalloc108.c"
  "${REF}/analysis/step106-opengl/integration108b2.5ZIRY1/fov108.c"
  "${REF}/analysis/step106-opengl/integration108b12.67wQhB/hud108.c"
  "${REF}/analysis/step106-opengl/integration108c7.cMNqbQ/crashfix108c7.c"
  "${REF}/analysis/step119-install/audit119w-adf7254u/engine/localization114f.c"
  "${REF}/analysis/step106-opengl/integration108b7.WjetEF/spriteclip108.c"
  platform/guest_mem120.c
  $<TARGET_OBJECTS:lift_donald> $<TARGET_OBJECTS:lift_glidx>
  $<TARGET_OBJECTS:lift_wavpwbvr> $<TARGET_OBJECTS:lift_apmp5bvr>)
 target_include_directories(DonaldRecompiledLinux PRIVATE "${HLE}" "${RT}" "${REF}/generated/donald" "${REF}/analysis/step96-input-queue")
 target_compile_options(DonaldRecompiledLinux PRIVATE -O1)
 target_link_options(DonaldRecompiledLinux PRIVATE -no-pie -rdynamic -Wl,--wrap=d3d_raster_flush -Wl,--wrap=SDL_RenderPresent -Wl,--wrap=win32hle_register)
 target_link_libraries(DonaldRecompiledLinux PRIVATE dpc_platform PkgConfig::MEDIA Threads::Threads m dl)
 target_compile_options(lift_donald PRIVATE "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/cmake/donald-weak.h\"")
 target_compile_options(lift_glidx PRIVATE "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/cmake/glidx-weak.h\"")
endif()
