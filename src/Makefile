# BLEND = the BLEND library (blend.h, blend*.c) + its glue for minimap2 (blend_mm.c, blend_presets.c)
#         + minimap2 (the folder minimap2/: the original, apart from the hooks that call the glue).
#   make            the program ./blend. x86-64: the SSE2, SSE4.1 and AVX2 kernels are in one binary and the best
#                   one the CPU supports is used at run time. AArch64 (Linux, Apple silicon): the NEON kernel.
#   make avx512=1   x86-64: with the AVX-512 kernel as well
#   make test       tests of the BLEND library (every kernel must give the seeds of the plain C code)
#   make example    an example that uses the BLEND library without minimap2 (see README.md)
#   make clean
# The options of minimap2's own Makefile (asan=1, tsan=1, sse2only=1, arm_neon=1, aarch64=1) work here too.
CFLAGS=		-g -Wall -O2
CPPFLAGS=	-DHAVE_KALLOC
INCLUDES=	-I. -Iminimap2
MM2=		minimap2
PROG=		blend
LIBS=		-lm -lz -lpthread
OBJS=		blend.o blend_scalar.o blend_mm.o blend_presets.o
KERNELS=
DEFS=
MM2_ARGS=

ifneq ($(filter arm64 aarch64,$(shell uname -m)),)
	aarch64=1
endif
ifneq ($(aarch64),)
	arm_neon=1
	MM2_ARGS+=aarch64=1
endif

ifeq ($(arm_neon),)	# x86-64
	KERNELS+=blend_sse2.o blend_sse41.o blend_avx2.o
	DEFS+=-DBLEND_HAVE_SSE2 -DBLEND_HAVE_SSE41 -DBLEND_HAVE_AVX2
ifneq ($(avx512),)
	KERNELS+=blend_avx512.o
	DEFS+=-DBLEND_HAVE_AVX512
endif
else				# ARM
	KERNELS+=blend_neon.o
	DEFS+=-DBLEND_HAVE_NEON
	MM2_ARGS+=arm_neon=1
ifeq ($(aarch64),)
	CFLAGS+=-mfpu=neon
endif
endif

ifneq ($(asan),)
	CFLAGS+=-fsanitize=address
	LIBS+=-fsanitize=address -ldl
endif

ifneq ($(tsan),)
	CFLAGS+=-fsanitize=thread
	LIBS+=-fsanitize=thread -ldl
endif

.PHONY:all test example clean FORCE
.SUFFIXES:.c .o

.c.o:
		$(CC) -c $(CFLAGS) $(CPPFLAGS) $(INCLUDES) $(DEFS) $< -o $@

all:$(PROG)

$(PROG):$(OBJS) $(KERNELS) $(MM2)/main.o $(MM2)/libminimap2.a
		$(CC) $(CFLAGS) $(OBJS) $(KERNELS) $(MM2)/main.o -o $@ -L$(MM2) -lminimap2 $(LIBS)

# minimap2 is built by its own Makefile; it only needs to find blend.h
$(MM2)/main.o $(MM2)/libminimap2.a:FORCE
		+$(MAKE) -C $(MM2) CPPFLAGS="$(CPPFLAGS) -I.." $(MM2_ARGS) main.o libminimap2.a

# each kernel is compiled for its own instruction set and only runs on a CPU that has it
blend_sse2.o:blend_sse2.c
		$(CC) -c $(CFLAGS) -msse2 $(CPPFLAGS) $(INCLUDES) $< -o $@

blend_sse41.o:blend_sse41.c
		$(CC) -c $(CFLAGS) -msse4.1 $(CPPFLAGS) $(INCLUDES) $< -o $@

blend_avx2.o:blend_avx2.c
		$(CC) -c $(CFLAGS) -mavx2 $(CPPFLAGS) $(INCLUDES) $< -o $@

blend_avx512.o:blend_avx512.c
		$(CC) -c $(CFLAGS) -mavx512f -mavx512bw $(CPPFLAGS) $(INCLUDES) $< -o $@

blend.o blend_scalar.o $(KERNELS):blend.h blend_priv.h blend_impl.h
blend_mm.o blend_presets.o:blend.h $(MM2)/mmpriv.h $(MM2)/minimap.h

tests/test_kernels:tests/test_kernels.c blend.o blend_scalar.o $(KERNELS)
		$(CC) $(CFLAGS) $(INCLUDES) $< blend.o blend_scalar.o $(KERNELS) -o $@ $(LIBS)

test:tests/test_kernels
		./tests/test_kernels

example/shared_seeds:example/shared_seeds.c blend.o blend_scalar.o $(KERNELS)
		$(CC) $(CFLAGS) $(INCLUDES) $< blend.o blend_scalar.o $(KERNELS) -o $@ $(LIBS)

example:example/shared_seeds
		./example/shared_seeds

clean:
		rm -fr *.o $(PROG) tests/test_kernels example/shared_seeds *.dSYM tests/*.dSYM example/*.dSYM
		+$(MAKE) -C $(MM2) clean
