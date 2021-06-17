# Makefile for TinyScheme
# Time-stamp: <2002-06-24 14:13:27 gildea>

CC = gcc -fpic
#CC = tcc -fPIC
#DEBUG=-Os -fno-asynchronous-unwind-tables -ffunction-sections -Wl,--gc-sections -Wall -Wextra -Wno-switch -Wno-unused-parameter -g -pg --profile # -Wno-unused-function
DEBUG=-Os -fomit-frame-pointer -fno-asynchronous-unwind-tables -ffunction-sections -Wl,--gc-sections -Wall -Wextra -Wno-switch -Wno-unused-parameter -g # -Wno-unused-function
Osuf=o
SOsuf=so
LIBsuf=a
EXE_EXT=
LIBPREFIX=lib
OUT = -o $@
RM= -rm -f
AR= ar crs

# Linux
LD = gcc
#LD = tcc
LDFLAGS = -shared
SYS_LIBS= -ldl -lm
PLATFORM_FEATURES= 

# Cygwin
#PLATFORM_FEATURES = -DUSE_STRLWR=0

# MinGW/MSYS
#SOsuf=dll
#PLATFORM_FEATURES = -DUSE_STRLWR=0

# Mac OS X
#LD = gcc
#LDFLAGS = --dynamiclib
#DEBUG=-g -Wno-char-subscripts -O
#SYS_LIBS= -ldl
#PLATFORM_FEATURES= -DUSE_STRLWR=1 -D__APPLE__=1 -DOSX=1


# Solaris
#SYS_LIBS= -ldl -lc
#Osuf=o
#SOsuf=so
#EXE_EXT=
#LD = ld
#LDFLAGS = -G -Bsymbolic -z text
#LIBPREFIX = lib
#OUT = -o $@

FEATURES = $(PLATFORM_FEATURES) -DUSE_DL=1 -DUSE_MATH=1 -DUSE_ASCII_NAMES=1 -DDUMP_CLOSURE=1

OBJS = tr7.$(Osuf)

LIBTARGET = $(LIBPREFIX)tr7.$(SOsuf)
STATICLIBTARGET = $(LIBPREFIX)tr7.$(LIBsuf)

all: $(LIBTARGET) $(STATICLIBTARGET) tr7$(EXE_EXT)

%.$(Osuf): %.c
	$(CC) -I. -c $(DEBUG) $(FEATURES) $(DL_FLAGS) $<

$(LIBTARGET): $(OBJS)
	$(LD) $(LDFLAGS) $(OUT) $(OBJS) $(SYS_LIBS)

tr7$(EXE_EXT): $(OBJS)
	$(CC) -o $@ $(DEBUG) $(OBJS) $(SYS_LIBS)

$(STATICLIBTARGET): $(OBJS)
	$(AR) $@ $(OBJS)

$(OBJS): tr7.h

clean:
	$(RM) $(OBJS) $(LIBTARGET) $(STATICLIBTARGET) tr7$(EXE_EXT)
	$(RM) tr7.ilk tr7.map tr7.pdb tr7.exp
	$(RM) tr7.ilk tr7.map tr7.pdb tr7.lib tr7.exp
	$(RM) *~

TAGS_SRCS = tr7.h tr7.c tr7-private.h

tags: TAGS
TAGS: $(TAGS_SRCS)
	etags $(TAGS_SRCS)

