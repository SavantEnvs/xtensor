#!/usr/bin/env bash
#
# mayhem/build.sh — build the xtensor fuzz harnesses and upstream's doctest suite.
#
# xtensor is header-only: the "project" is compiled into each harness TU, so compiling the
# harnesses with $SANITIZER_FLAGS instruments all of xtensor's code that they reach. Dependencies
# (all header-only) come from the image, never the network: xtl from
# /opt/toolchains/deps/xtl-<ver>/include (Dockerfile), nlohmann-json and doctest from apt.
# Re-runnable and air-gapped: it only compiles; outputs go to /mayhem/<target>[-standalone]
# and the gitignored mayhem/out/ tree.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${XTL_INCLUDE:=/opt/toolchains/deps/xtl-0.8.2/include}"
: "${SRC:=/mayhem}"
: "${OUT:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
B="$SRC/mayhem/out"            # gitignored scratch for objects (mayhem/.gitignore)
mkdir -p "$B/obj" "$B/tests"


# 1) LSan-off hook + the standalone driver (compiled as C so its LLVMFuzzerTestOneInput keeps C linkage)
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$B/obj/lsan_off.o"
$CC  $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/obj/standalone_main.o"

# 2) Each harness: one object (xtensor instantiated + instrumented inside it), linked twice.
#    -fsanitize=fuzzer-no-link instruments the object for coverage; the engine is added at link.
TARGETS=(npy csv json manipulation assign views reducers)
# UBSan relaxation (manipulation and views only): xtensor's empty containers have a null data()
# and its steppers/views form `nullptr + offset` on zero-length dimensions before any access,
# which UBSan's pointer-overflow check reports on nearly every empty-array input. That benign
# pattern would mask everything else in these two API harnesses, so only that one check is off
# there; ASan (real out-of-bounds accesses) and the rest of UBSan stay on and halting.
relax_for() {
  case "$1" in manipulation|views) echo "-fno-sanitize=pointer-overflow" ;; *) echo "" ;; esac
}
build_one() {
  local t="$1" relax
  relax="$(relax_for "$t")"
  # shellcheck disable=SC2086
  $CXX -std=c++20 -O1 $SANITIZER_FLAGS $relax $DEBUG_FLAGS -fsanitize=fuzzer-no-link \
      -I"$SRC/include" -I"$XTL_INCLUDE" -I"$SRC/mayhem/harnesses" \
      -c "$SRC/mayhem/harnesses/fuzz_${t}.cpp" -o "$B/obj/fuzz_${t}.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE \
      "$B/obj/fuzz_${t}.o" "$B/obj/lsan_off.o" -o "$OUT/${t}"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS \
      "$B/obj/fuzz_${t}.o" "$B/obj/lsan_off.o" "$B/obj/standalone_main.o" -o "$OUT/${t}-standalone"
}
build_test_obj() {
  local t="$1"
  # shellcheck disable=SC2086
  $CXX -std=c++20 -O1 $COVERAGE_FLAGS -I"$SRC/include" -I"$XTL_INCLUDE" -I"$SRC/test" \
      -c "$SRC/test/${t}.cpp" -o "$B/tests/${t}.o"
}
export -f relax_for build_one build_test_obj
export B OUT SRC XTL_INCLUDE
printf '%s\n' "${TARGETS[@]}" | xargs -P "$MAYHEM_JOBS" -I{} bash -c 'set -euo pipefail; build_one "$1"' _ {}

# 3) Upstream's own doctest suite, with NORMAL flags: every file of test/CMakeLists.txt's
#    test_xtensor_lib runner (main.cpp + COMMON_BASE + XTENSOR_TESTS + the nlohmann_json-gated
#    test_xjson/test_xmime/test_xexpression_holder), one object per file, linked into one runner.
#    test.sh runs it from test/ (the npy tests read test/files/xnpy_files relative to cwd).
#    test_xsimd.cpp / test_xsimd8.cpp are kept: without XTENSOR_USE_XSIMD they build and run their
#    scalar paths, as in upstream's non-xsimd CI jobs (xsimd itself is not in the image).
#    Left out, with the reason:
#      test_xmasked_view  does not compile at this upstream commit with xtl 0.8.0/0.8.2 under
#                         clang 19 or gcc 14: xassigner.hpp:733 assigns into an
#                         xtl::xmasked_value<double&, bool&> (deleted copy-assignment /
#                         const double -> double& binding in xmasked_value.hpp:123).
TESTS=(main
  # COMMON_BASE
  test_xadaptor_semantic test_xarray_adaptor test_xarray test_xblockwise_reducer test_xbroadcast
  test_xbuilder test_xcontainer_semantic test_xeval test_xexception test_xexpression
  test_xexpression_traits test_xfunction test_xfunc_on_xexpression test_xmultiindex_iterator
  test_xiterator test_xmath test_xoperation test_xoptional_assembly test_xreducer test_xscalar
  test_xscalar_semantic test_xshape test_xstorage test_xstrided_view test_xstrides test_xtensor
  test_xtensor_adaptor test_xtensor_semantic test_xview test_xview_semantic test_xutils test_xsimd8
  # XTENSOR_TESTS (minus test_xmasked_view, see above)
  test_xaccumulator test_xadapt test_strided_assign test_xassign test_xaxis_iterator
  test_xaxis_slice_iterator test_xbuffer_adaptor test_xchunked_array test_xchunked_view test_xcomplex
  test_xcsv test_xdatesupport test_xdynamic_view test_xfunctor_adaptor test_xfixed test_xfft
  test_xhistogram test_xpad test_xindex_view test_xinfo test_xio test_xlayout test_xmanipulation
  test_xmath_result_type test_xnan_functions test_xnoalias test_xnorm test_xnpy test_xoptional
  test_xoptional_assembly_adaptor test_xoptional_assembly_storage test_xset_operation test_xrandom
  test_xrepeat test_xsort test_xsimd test_xvectorize test_extended_xmath_interp
  test_extended_broadcast_view test_extended_xmath_reducers test_extended_xhistogram
  test_extended_xsort test_sfinae
  # nlohmann_json-gated
  test_xjson test_xmime test_xexpression_holder)
printf '%s\n' "${TESTS[@]}" | xargs -P "$MAYHEM_JOBS" -I{} bash -c 'set -euo pipefail; build_test_obj "$1"' _ {}
objs=()
for t in "${TESTS[@]}"; do objs+=("$B/tests/${t}.o"); done
$CXX $COVERAGE_FLAGS "${objs[@]}" -lpthread -o "$B/xtensor_tests"
