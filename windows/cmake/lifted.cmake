#113D adds a strong alias to the weak original text renderer before menu override.
# Recover the exact alias in source, without relying on ELFobjcopy in aPE build.
file(READ "${REF}/generated/donald/recomp_0011.c" TEXT_BODY)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/recovered")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/recovered/recomp_0011.c" CONTENT "${TEXT_BODY}\nvoid native113d_original_text(void) __attribute__((alias(\"sub_004691A0\")));\n")
add_library(lift_donald OBJECT
 "${REF}/analysis/step69-yield/recomp_0000.step69.c"
 "${REF}/generated/donald/recomp_0001.c"
 "${REF}/generated/donald/recomp_0002.c"
 "${REF}/generated/donald/recomp_0003.c"
 "${REF}/generated/donald/recomp_0004.c"
 "${REF}/generated/donald/recomp_0005.c"
 "${REF}/generated/donald/recomp_0006.c"
 "${REF}/analysis/recomp_0007.jit33fixed.c"
 "${REF}/generated/donald/recomp_0008.c"
 "${REF}/generated/donald/recomp_0009.c"
 "${REF}/generated/donald/recomp_0010.c"
 "${CMAKE_CURRENT_BINARY_DIR}/recovered/recomp_0011.c"
 "${REF}/generated/donald/recomp_0012.c"
 "${REF}/generated/donald/recomp_0013.c"
 "${REF}/generated/donald/recomp_0014.c"
 "${REF}/generated/donald/recomp_0015.c"
 "${REF}/generated/donald/recomp_0016.c"
 "${REF}/generated/donald/recomp_0017.c"
 "${REF}/generated/donald/recomp_0018.c"
 "${REF}/generated/donald/recomp_dispatch.c"
)
target_include_directories(lift_donald PRIVATE "${RT}" "${HLE}" "${REF}/generated/donald")
target_compile_options(lift_donald PRIVATE -O1 -include "${REF}/generated/donald/recomp_funcs.h")
add_library(lift_glidx OBJECT
 "${REF}/analysis/renderer44.LJvcf9/generated/recomp_0000.c"
 "${REF}/analysis/renderer42.BkRpBl/renderer_dispatch.c"
)
target_include_directories(lift_glidx PRIVATE "${RT}" "${HLE}" "${REF}/analysis/renderer41.sKQugL/generated")
target_compile_options(lift_glidx PRIVATE -O1 -include "${REF}/analysis/renderer41.sKQugL/generated/recomp_funcs.h")
add_library(lift_wavpwbvr OBJECT
 "${REF}/analysis/step105-audio/lift105d17.3w4j0S/wavpwbvr/generated/recomp_0000.c"
 "${REF}/analysis/step105-audio/lift105d17.3w4j0S/wavpwbvr/generated/recomp_0001.c"
 "${REF}/analysis/step105-audio/lift105d17.3w4j0S/wavpwbvr/generated/recomp_0002.c"
 "${REF}/analysis/step105-audio/lift105d17.3w4j0S/wavpwbvr/generated/recomp_dispatch.c"
)
target_include_directories(lift_wavpwbvr PRIVATE "${RT}" "${HLE}" "${REF}/analysis/step105-audio/lift105d17.3w4j0S/wavpwbvr/generated")
target_compile_options(lift_wavpwbvr PRIVATE -O1 -include "${REF}/analysis/step105-audio/lift105d17.3w4j0S/wavpwbvr/generated/recomp_funcs.h")
target_compile_definitions(lift_wavpwbvr PRIVATE recomp_dispatch_table=donald_wav105_dispatch_table recomp_dispatch_count=donald_wav105_dispatch_count)
add_library(lift_apmp5bvr OBJECT
 "${REF}/analysis/step105-audio/lift105d17.3w4j0S/apmp5bvr/generated/recomp_0000.c"
 "${REF}/analysis/step105-audio/lift105d17.3w4j0S/apmp5bvr/generated/recomp_0001.c"
 "${REF}/analysis/step105-audio/lift105d17.3w4j0S/apmp5bvr/generated/recomp_dispatch.c"
)
target_include_directories(lift_apmp5bvr PRIVATE "${RT}" "${HLE}" "${REF}/analysis/step105-audio/lift105d17.3w4j0S/apmp5bvr/generated")
target_compile_options(lift_apmp5bvr PRIVATE -O1 -include "${REF}/analysis/step105-audio/lift105d17.3w4j0S/apmp5bvr/generated/recomp_funcs.h")
target_compile_definitions(lift_apmp5bvr PRIVATE recomp_dispatch_table=donald_adpcm105_dispatch_table recomp_dispatch_count=donald_adpcm105_dispatch_count)
