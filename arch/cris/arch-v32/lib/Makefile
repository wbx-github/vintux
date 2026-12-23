#
# Makefile for Etrax-specific library files..
#

lib-y  := checksum.o string.o usercopy.o memset.o delay.o strcmp.o

# do not turn the loops in memset() and memcpy() into calls to themselves
CFLAGS_memset.o += -fno-tree-loop-distribute-patterns
CFLAGS_string.o += -fno-tree-loop-distribute-patterns
