#ifdef __APPLE__
.section __TEXT,__const
.p2align 4
.globl _pocket_start, _pocket_end
_pocket_start:
.incbin POCKET_ASSET
_pocket_end:
#else
.section .rodata
.p2align 4
.global pocket_start, pocket_end
pocket_start:
.incbin POCKET_ASSET
pocket_end:
.section .note.GNU-stack,"",@progbits
#endif
