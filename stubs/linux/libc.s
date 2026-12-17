	.text
	.globl dlopen
	.type dlopen, %function
dlopen:
	.globl dlsym
	.type dlsym, %function
dlsym:
	.globl dlclose
	.type dlclose, %function
dlclose:
	.globl dlerror
	.type dlerror, %function
dlerror:
	.globl sigaction
	.type sigaction, %function
sigaction:
	.globl siglongjmp
	.type siglongjmp, %function
siglongjmp:
	.globl __sigsetjmp
	.type __sigsetjmp, %function
__sigsetjmp:
	.byte 0
