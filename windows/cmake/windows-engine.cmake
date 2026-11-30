option(DPC_BUILD_WINDOWS_ENGINE "Build the real native Windows119W engine" OFF)
if(DPC_BUILD_WINDOWS_ENGINE)
 if(NOT WIN32 OR NOT DPC_BUILD_LIFTED)
  message(FATAL_ERROR "Windows engine requires MinGW and the full lifted code")
 endif()
 set(ENGINE "${CMAKE_CURRENT_SOURCE_DIR}/engine")
 set(MEDIA "${CMAKE_CURRENT_SOURCE_DIR}/deps/msys2/ucrt64")
 find_package(SDL2 CONFIG REQUIRED)
 add_executable(DonaldRecompiled
  "${ENGINE}/pcrecomp/runtime/win32hle/advapi32.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/bink.c"
  "${ENGINE}/analysis/step106-opengl/integration112c.lrzB65/d3d112c.c"
  "${ENGINE}/analysis/step106-opengl/integration112h.E3CJd3/d3d_raster.step106b.c"
  "${ENGINE}/analysis/step106-opengl/integration112c.lrzB65/ddraw112c.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/dinput.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/dsound.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/gdi32.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/gdidc.c"
  "${ENGINE}/analysis/step119-install/audit119w-adf7254u/engine/path114g.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/host.c"
  "${ENGINE}/analysis/step105-audio/integration105e7.4qsoFQ/host_lite.step105e7.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/kernel32.c"
  "${ENGINE}/analysis/step99-save-load/kernel32_crt.step99.c"
  "${ENGINE}/analysis/step103-localization/manual-rebuild/kernel32_ext.step103f.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/lz32.c"
  "${ENGINE}/analysis/step105-audio/integration105e7.4qsoFQ/module.step105e7.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/mss.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/ole32.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/pe_loader.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/present.c"
  "${ENGINE}/analysis/step119-install/audit119w-adf7254u/engine/screen114f.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/storage.c"
  "${ENGINE}/analysis/step105-audio/integration105e17.CjIx8H/user32.step105e17.c"
  "${ENGINE}/analysis/step105-audio/integration105e17.CjIx8H/winmm.step105e17.c"
  "${ENGINE}/pcrecomp/runtime/win32hle/wsock32.c"
  "${ENGINE}/analysis/step106-opengl/integration108c2.P4wrn9/timing108c2.c"
  "${ENGINE}/analysis/step119-install/audit119w-adf7254u/engine/fmv114g.c"
  "${ENGINE}/analysis/step101-save-discovery/source/launch.step101.c"
  "${ENGINE}/build/donald_searchpath.c"
  "${ENGINE}/build/donald_heap.c"
  "${ENGINE}/build/donald_guest_probe.c"
  "${ENGINE}/analysis/donald_cd.step30.c"
  "${ENGINE}/analysis/donald_dynapi.step30.c"
  "${ENGINE}/analysis/donald_transient.step33fixed.c"
  "${ENGINE}/analysis/donald_crt.step34.c"
  "${ENGINE}/analysis/donald_crt.step35.c"
  "${ENGINE}/analysis/donald_crt.step36.c"
  "${ENGINE}/analysis/donald_crt.step37.c"
  "${ENGINE}/analysis/donald_crt.step38.c"
  "${ENGINE}/analysis/step70-cipow/donald_crt.step70.c"
  "${ENGINE}/analysis/step71-floor/donald_crt.step71.c"
  "${ENGINE}/analysis/step72-ftol/donald_crt.step72.c"
  "${ENGINE}/analysis/step101-save-discovery/source/donald_crt.step101.c"
  "${ENGINE}/analysis/step119-install/audit119w-adf7254u/engine/menu115d.c"
  "${ENGINE}/analysis/step106-opengl/integration108c1.AD7ZhW/resalloc108.c"
  "${ENGINE}/analysis/step106-opengl/integration108b2.5ZIRY1/fov108.c"
  "${ENGINE}/analysis/step106-opengl/integration108b12.67wQhB/hud108.c"
  "${ENGINE}/analysis/step106-opengl/integration108c7.cMNqbQ/crashfix108c7.c"
  "${ENGINE}/analysis/step119-install/audit119w-adf7254u/engine/localization114f.c"
  "${ENGINE}/analysis/step106-opengl/integration108b7.WjetEF/spriteclip108.c"
  "${ENGINE}/analysis/step121-autosave/autosave121d.c"
  platform/guest_mem120.c
  platform/utf8_entry.c platform/dpc_fs.c platform/dpc_compat.c platform/dpc_gl.c platform/dpc_socket.c
  $<TARGET_OBJECTS:lift_donald> $<TARGET_OBJECTS:lift_glidx>
  $<TARGET_OBJECTS:lift_wavpwbvr> $<TARGET_OBJECTS:lift_apmp5bvr>)
 target_include_directories(DonaldRecompiled PRIVATE "${ENGINE}/pcrecomp/runtime/win32hle" "${RT}" "${ENGINE}/generated/donald" "${ENGINE}/analysis/step96-input-queue" "${MEDIA}/include")
 target_compile_options(DonaldRecompiled PRIVATE -O1 -g -Wno-incompatible-pointer-types)
 # HLE names deliberately do not include windows.h. Native adapters do.
 get_target_property(engine_sources DonaldRecompiled SOURCES)
 foreach(src IN LISTS engine_sources)
  if(src MATCHES "^${ENGINE}/")
   set_property(SOURCE "${src}" APPEND PROPERTY COMPILE_OPTIONS "-include" "${CMAKE_CURRENT_SOURCE_DIR}/platform/dpc_compat.h")
  endif()
 endforeach()
 set_source_files_properties("${ENGINE}/analysis/step101-save-discovery/source/launch.step101.c" PROPERTIES COMPILE_DEFINITIONS "main=dpc_main;SDL_MAIN_HANDLED")
 target_link_options(DonaldRecompiled PRIVATE -municode -Wl,--wrap=d3d_raster_flush -Wl,--wrap=SDL_RenderPresent -Wl,--wrap=win32hle_register)
 target_link_libraries(DonaldRecompiled PRIVATE dpc_platform SDL2::SDL2 Threads::Threads winpthread opengl32 dbghelp ntdll ws2_32 iphlpapi)
 foreach(lib avformat avcodec avutil swscale swresample ass SDL2_ttf)
  target_link_libraries(DonaldRecompiled PRIVATE "${MEDIA}/lib/lib${lib}.dll.a")
 endforeach()
 target_compile_options(lift_donald PRIVATE "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/cmake/donald-weak.h\"")
 target_compile_options(lift_glidx PRIVATE "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/cmake/glidx-weak.h\"")
endif()
if(WIN32)
 add_executable(dpc_windows_integration_test tests/windows_integration_test.c platform/dpc_fs.c)
 target_link_libraries(dpc_windows_integration_test PRIVATE dpc_platform ntdll)
 target_compile_options(dpc_windows_integration_test PRIVATE -UNDEBUG)
endif()

if(WIN32)
 foreach(pair "73;strncpy" "74;strncat")
  list(GET pair 0 step)
  list(GET pair 1 func)
  add_executable(dpc_${func}_test tests/windows_${func}.c tests/ftol_registry_unused.c "${CMAKE_CURRENT_SOURCE_DIR}/engine/analysis/step${step}-${func}/donald_crt.step${step}.c" platform/dpc_compat.c)
  target_link_libraries(dpc_${func}_test PRIVATE dpc_guest_memory dbghelp)
  target_compile_options(dpc_${func}_test PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
  set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/engine/analysis/step${step}-${func}/donald_crt.step${step}.c" APPEND PROPERTY COMPILE_OPTIONS "-include" "${CMAKE_CURRENT_SOURCE_DIR}/platform/dpc_compat.h")
  target_link_options(dpc_${func}_test PRIVATE -Wl,--gc-sections)
 endforeach()
endif()
if(WIN32)
 add_executable(dpc_game_input_driver tests/game_input_driver.c)
 target_link_libraries(dpc_game_input_driver PRIVATE user32)
endif()

if(WIN32)
 add_executable(dpc_autosave122c_test tests/autosave122c_policy.c)
 target_include_directories(dpc_autosave122c_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/platform")
 target_compile_options(dpc_autosave122c_test PRIVATE -UNDEBUG)
endif()
