; Native x86-64 memory copy. One NASM source supports System V (ELF/Mach-O)
; and Win64 (COFF). Every used register is volatile in the selected ABI.
; Only the invalid-pointer path delegates to the existing C diagnostic path.
; Valid calls never call C or libc, regardless of length. SSE2 is a baseline
; x86-64 feature; AVX2 is used only after CPU+OS state support is established.
bits 64
default rel

%ifidn __OUTPUT_FORMAT__,macho64
    %define COPY _lh_memory_std_copy
    %define INVALID _lh_memory_std_backend_invalid
%else
    %define COPY lh_memory_std_copy
    %define INVALID lh_memory_std_backend_invalid
%endif

section .data
; 0 unknown, 1 SSE2 only, 2 AVX2 usable. Aligned byte reads/writes are atomic
; on x86; concurrent first probes can only publish the same host capability.
align 4
avx2_kind: db 0

section .text
align 16
global COPY
extern INVALID
COPY:
%ifidn __OUTPUT_FORMAT__,win64
    %define D rcx
    %define S rdx
    %define N r8
%else
    %define D rdi
    %define S rsi
    %define N rdx
%endif
    test D, D
    jz invalid_pointer
    test S, S
    jz invalid_pointer
.valid:
copy_valid equ $
    lea rax, [D+N]
    cmp N, 1
    jbe .tiny1
    cmp N, 64
    jbe .tail
    cmp N, 256
    jb .sse_loop
    cmp byte [avx2_kind], 2
    je .avx_begin
    cmp byte [avx2_kind], 1
    je .sse_loop

    call probe_avx2
    lea rax, [D+N]
    cmp byte [avx2_kind], 2
    je .avx_begin
    jmp .sse_loop

    ; Only read the next 128 bytes, then advance. Unlike overlapping final
    ; block stores this remains correct for forward overlapping ranges.
align 16
.avx_begin:
    cmp N, 1024
    jb .avx_loop
    ; Peel exactly the prefix, so forward overlap remains valid.
    mov r10, D
    neg r10
    and r10d, 31
    jz .avx_big_loop
    sub N, r10
    test r10b, 16
    jz .avx_head8
    movdqu xmm0, [S]
    movdqu [D], xmm0
    add S, 16
    add D, 16
.avx_head8:
    test r10b, 8
    jz .avx_head4
    mov r11, [S]
    mov [D], r11
    add S, 8
    add D, 8
.avx_head4:
    test r10b, 4
    jz .avx_head2
    mov r11d, [S]
    mov [D], r11d
    add S, 4
    add D, 4
.avx_head2:
    test r10b, 2
    jz .avx_head1
    mov r11w, [S]
    mov [D], r11w
    add S, 2
    add D, 2
.avx_head1:
    test r10b, 1
    jz .avx_big_loop
    mov r11b, [S]
    mov [D], r11b
    inc S
    inc D
.avx_big_loop:
    cmp N, 256
    jb .avx_loop
    vmovdqu ymm0, [S]
    vmovdqu ymm1, [S+32]
    vmovdqu ymm2, [S+64]
    vmovdqu ymm3, [S+96]
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm1
    vmovdqu [D+64], ymm2
    vmovdqu [D+96], ymm3
    vmovdqu ymm0, [S+128]
    vmovdqu ymm1, [S+160]
    vmovdqu ymm2, [S+192]
    vmovdqu ymm3, [S+224]
    vmovdqu [D+128], ymm0
    vmovdqu [D+160], ymm1
    vmovdqu [D+192], ymm2
    vmovdqu [D+224], ymm3
    add D, 256
    add S, 256
    sub N, 256
    jmp .avx_big_loop
.avx_loop:
    cmp N, 128
    jb .avx_tail
    vmovdqu ymm0, [S]
    vmovdqu ymm1, [S+32]
    vmovdqu ymm2, [S+64]
    vmovdqu ymm3, [S+96]
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm1
    vmovdqu [D+64], ymm2
    vmovdqu [D+96], ymm3
    add D, 128
    add S, 128
    sub N, 128
    jmp .avx_loop
.avx_tail:
    vzeroupper
    ; Last 0..127 bytes are handled by the same exact SSE2 path.
align 16
.sse_loop:
    cmp N, 64
    jbe .tail
    movdqu xmm0, [S]
    movdqu xmm1, [S+16]
    movdqu xmm2, [S+32]
    movdqu xmm3, [S+48]
    movdqu [D], xmm0
    movdqu [D+16], xmm1
    movdqu [D+32], xmm2
    movdqu [D+48], xmm3
    add D, 64
    add S, 64
    sub N, 64
    jmp .sse_loop
align 16
.tail:
    cmp N, 16
    jb .tiny
    cmp N, 32
    jbe .tail16
copy_small_wide equ $
    movdqu xmm0, [S]
    movdqu xmm1, [S+16]
    movdqu xmm2, [S+N-32]
    movdqu xmm3, [S+N-16]
    movdqu [D], xmm0
    movdqu [D+16], xmm1
    movdqu [D+N-32], xmm2
    movdqu [D+N-16], xmm3
    ret
.tail16:
    movdqu xmm0, [S]
    movdqu xmm1, [S+N-16]
    movdqu [D], xmm0
    movdqu [D+N-16], xmm1
    ret
align 16
.tiny:
    cmp N, 8
    jb .tiny4
    mov r11, [S]
    mov r9, [S+N-8]
    mov [D], r11
    mov [D+N-8], r9
    ret
.tiny4:
    cmp N, 4
    jb .tiny2
    mov r11d, [S]
    mov r9d, [S+N-4]
    mov [D], r11d
    mov [D+N-4], r9d
    ret
.tiny2:
    cmp N, 2
    jb .tiny1
    movzx r11d, word [S]
    movzx r9d, word [S+N-2]
    mov [D], r11w
    mov [D+N-2], r9w
    ret
.tiny1:
    test N, N
    jz .done
    mov r11b, [S]
    mov [D], r11b
.done:
    ret

; Private calling convention: preserve both ABIs' argument registers.
; The caller has no local stack frame; the helper does not use Win64 shadow
; space, does not call anything, and has unwind metadata for its sole push.
align 16
probe_avx2:
    push rbx
probe_prologue_end:
    movq xmm4, rcx
    movq xmm5, rdx
    xor eax, eax
    cpuid
    cmp eax, 7
    jb .no
    mov eax, 1
    cpuid
    and ecx, 0x18000000
    cmp ecx, 0x18000000
    jne .no
    xor ecx, ecx
    xgetbv
    and eax, 6
    cmp eax, 6
    jne .no
    mov eax, 7
    xor ecx, ecx
    cpuid
    test ebx, 0x20
    jz .no
    mov byte [avx2_kind], 2
    jmp .finish
.no:
    mov byte [avx2_kind], 1
.finish:
    movq rcx, xmm4
    movq rdx, xmm5
    pop rbx
    ret
probe_end:

invalid_pointer:
%ifidn __OUTPUT_FORMAT__,win64
    xor ecx, ecx
%else
    xor edi, edi
%endif
    ; Preserve the public null-pointer assertion, including the zero-size
    ; assert, via the existing checked path. Never entered for valid pointers.
%ifidn __OUTPUT_FORMAT__,elf64
    jmp INVALID wrt ..plt
%else
    jmp INVALID
%endif


; The remaining entry points use the same ABI argument aliases. Each algorithm
; stays inside this assembly translation unit; the invalid-pointer diagnostic
; is the only external edge.
%ifidn __OUTPUT_FORMAT__,macho64
    %define SYM(x) _ %+ x
%else
    %define SYM(x) x
%endif

section .text
align 16
global SYM(lh_memory_std_copy_words)
global SYM(lh_memory_std_copy_mismatched)
SYM(lh_memory_std_copy_words):
SYM(lh_memory_std_copy_mismatched):
    jmp copy_valid

align 16
global SYM(lh_memory_std_move)
SYM(lh_memory_std_move):
    test D, D
    jz invalid_pointer
    test S, S
    jz invalid_pointer
    cmp N, 16
    jbe .move_tiny
    cmp N, 32
    jbe .move_32
    cmp N, 64
    jbe .move_small
    cmp D, S
    jbe copy_valid
    mov rax, D
    sub rax, S
    cmp rax, N
    jae copy_valid
    jmp SYM(lh_memory_std_rcopy_words)
.move_tiny:
    lea rax, [D+N]
    cmp N, 16
    je .move_16
    cmp N, 8
    jb .move_4
    mov r11, [S]
    mov r9, [S+N-8]
    mov [D], r11
    mov [D+N-8], r9
    ret
.move_4:
    cmp N, 4
    jb .move_2
    mov r11d, [S]
    mov r9d, [S+N-4]
    mov [D], r11d
    mov [D+N-4], r9d
    ret
.move_2:
    cmp N, 2
    jb .move_one
    movzx r11d, word [S]
    movzx r9d, word [S+N-2]
    mov [D], r11w
    mov [D+N-2], r9w
    ret
.move_one:
    test N, N
    jz .move_done
    mov r11b, [S]
    mov [D], r11b
.move_done:
    ret
.move_16:
    mov r11, [S]
    mov r9, [S+8]
    mov [D], r11
    mov [D+8], r9
    ret
.move_32:
    ; The four machine-word loads finish before any store. On a
    ; repeatedly overlapping move this avoids wide store-forward stalls.
    mov r11, [S]
    mov r9, [S+8]
    mov r10, [S+N-16]
    mov rax, [S+N-8]
    mov [D], r11
    mov [D+8], r9
    mov [D+N-16], r10
    mov [D+N-8], rax
    lea rax, [D+N]
    ret
.move_small:
    lea rax, [D+N]
    jmp copy_small_wide

align 16
global SYM(lh_memory_std_rcopy)
SYM(lh_memory_std_rcopy):
    test D, D
    jz invalid_pointer
    test S, S
    jz invalid_pointer
    mov rax, D
    jmp reverse_copy_body

global SYM(lh_memory_std_rcopy_words)
SYM(lh_memory_std_rcopy_words):
    lea rax, [D+N]
reverse_copy_body:
    cmp N, 64
    jb .sse_begin
    cmp byte [avx2_kind], 0
    jne .reverse_kind
    cmp N, 256
    jb .sse_begin
    movq xmm3, rax
    call probe_avx2
    movq rax, xmm3
.reverse_kind:
    cmp byte [avx2_kind], 2
    jne .sse_begin
    cmp N, 128
    jbe .avx_reverse_medium
    cmp N, 160
    jb .avx_reverse_begin
    cmp N, 256
    ja .avx_reverse_begin
%ifnidn __OUTPUT_FORMAT__,win64
    ; System V can use all eight vector registers without spills. The
    ; Win64 ABI preserves XMM6/7, so it uses the six-register path below.
    cmp N, 192
    ja .avx_reverse256
%endif
    cmp N, 224
    jae .avx_reverse192
    vmovdqu ymm0, [S+N-128]
    vmovdqu ymm1, [S+N-96]
    vmovdqu ymm2, [S+N-64]
    vmovdqu ymm3, [S+N-32]
    vmovdqu [D+N-128], ymm0
    vmovdqu [D+N-96], ymm1
    vmovdqu [D+N-64], ymm2
    vmovdqu [D+N-32], ymm3
    sub N, 128
    jmp .avx_reverse_medium
%ifnidn __OUTPUT_FORMAT__,win64
.avx_reverse256:
    vmovdqu ymm0, [S]
    vmovdqu ymm1, [S+32]
    vmovdqu ymm2, [S+64]
    vmovdqu ymm3, [S+96]
    vmovdqu ymm4, [S+N-128]
    vmovdqu ymm5, [S+N-96]
    vmovdqu ymm6, [S+N-64]
    vmovdqu ymm7, [S+N-32]
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm1
    vmovdqu [D+64], ymm2
    vmovdqu [D+96], ymm3
    vmovdqu [D+N-128], ymm4
    vmovdqu [D+N-96], ymm5
    vmovdqu [D+N-64], ymm6
    vmovdqu [D+N-32], ymm7
    vzeroupper
    ret
%endif
.avx_reverse192:
    vmovdqu ymm0, [S+N-192]
    vmovdqu ymm1, [S+N-160]
    vmovdqu ymm2, [S+N-128]
    vmovdqu ymm3, [S+N-96]
    vmovdqu ymm4, [S+N-64]
    vmovdqu ymm5, [S+N-32]
    vmovdqu [D+N-192], ymm0
    vmovdqu [D+N-160], ymm1
    vmovdqu [D+N-128], ymm2
    vmovdqu [D+N-96], ymm3
    vmovdqu [D+N-64], ymm4
    vmovdqu [D+N-32], ymm5
    sub N, 192
    jmp .avx_reverse64
.avx_reverse_begin:
    add D, N
    add S, N
    cmp N, 1024
    jb .avx_reverse
    mov r11, D
    and r11d, 31
.avx_reverse_peel:
    test r11d, r11d
    jz .avx_reverse
    dec D
    dec S
    dec N
    mov r10b, [S]
    mov [D], r10b
    dec r11d
    jmp .avx_reverse_peel
.avx_reverse:
    cmp N, 128
    jb .avx_reverse_tail
    sub D, 128
    sub S, 128
    vmovdqu ymm0, [S]
    vmovdqu ymm1, [S+32]
    vmovdqu ymm2, [S+64]
    vmovdqu ymm3, [S+96]
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm1
    vmovdqu [D+64], ymm2
    vmovdqu [D+96], ymm3
    sub N, 128
    jmp .avx_reverse
.avx_reverse_medium:
    cmp N, 64
    jbe .avx_reverse64
    vmovdqu ymm0, [S]
    vmovdqu ymm1, [S+32]
    vmovdqu ymm2, [S+N-64]
    vmovdqu ymm3, [S+N-32]
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm1
    vmovdqu [D+N-64], ymm2
    vmovdqu [D+N-32], ymm3
    vzeroupper
    ret
.avx_reverse_tail:
    cmp N, 32
    jb .avx_reverse_small
    sub D, N
    sub S, N
    cmp N, 64
    jbe .avx_reverse64
    vmovdqu ymm0, [S]
    vmovdqu ymm1, [S+32]
    vmovdqu ymm2, [S+N-64]
    vmovdqu ymm3, [S+N-32]
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm1
    vmovdqu [D+N-64], ymm2
    vmovdqu [D+N-32], ymm3
    vzeroupper
    ret
.avx_reverse64:
    vmovdqu ymm0, [S]
    vmovdqu ymm1, [S+N-32]
    vmovdqu [D], ymm0
    vmovdqu [D+N-32], ymm1
    vzeroupper
    ret
.avx_reverse_small:
    vzeroupper
    jmp .rev_loop
.sse_begin:
    add D, N
    add S, N
.rev_loop:
    cmp N, 64
    jb .rev_word
    sub D, 64
    sub S, 64
    movdqu xmm0, [S]
    movdqu xmm1, [S+16]
    movdqu xmm2, [S+32]
    movdqu xmm3, [S+48]
    movdqu [D], xmm0
    movdqu [D+16], xmm1
    movdqu [D+32], xmm2
    movdqu [D+48], xmm3
    sub N, 64
    jmp .rev_loop
.rev_word:
    sub D, N
    sub S, N
    cmp N, 16
    jb .rev_tiny
    cmp N, 32
    jbe .rev16
    movdqu xmm0, [S]
    movdqu xmm1, [S+16]
    movdqu xmm2, [S+N-32]
    movdqu xmm3, [S+N-16]
    movdqu [D], xmm0
    movdqu [D+16], xmm1
    movdqu [D+N-32], xmm2
    movdqu [D+N-16], xmm3
    ret
.rev16:
    movdqu xmm0, [S]
    movdqu xmm1, [S+N-16]
    movdqu [D], xmm0
    movdqu [D+N-16], xmm1
    ret
.rev_tiny:
    cmp N, 8
    jb .rev_tiny4
    mov r11, [S]
    mov r9, [S+N-8]
    mov [D], r11
    mov [D+N-8], r9
    ret
.rev_tiny4:
    cmp N, 4
    jb .rev_tiny2
    mov r11d, [S]
    mov r9d, [S+N-4]
    mov [D], r11d
    mov [D+N-4], r9d
    ret
.rev_tiny2:
    cmp N, 2
    jb .rev_tiny1
    movzx r11d, word [S]
    movzx r9d, word [S+N-2]
    mov [D], r11w
    mov [D+N-2], r9w
    ret
.rev_tiny1:
    test N, N
    jz .rev_done
    mov r11b, [S]
    mov [D], r11b
.rev_done:
    ret
align 16
global SYM(lh_memory_std_copy_rev)
SYM(lh_memory_std_copy_rev):
    test D, D
    jz invalid_pointer
    test S, S
    jz invalid_pointer
    lea rax, [D+N]
    add D, N
.reverse_word:
    cmp N, 8
    jb .reverse_byte
    mov r11, [S]
    bswap r11
    sub D, 8
    mov [D], r11
    add S, 8
    sub N, 8
    jmp .reverse_word
.reverse_byte:
    test N, N
    jz .reverse_done
    dec D
    mov r11b, [S]
    mov [D], r11b
    inc S
    dec N
    jmp .reverse_byte
.reverse_done:
    ret

align 16
global SYM(lh_memory_std_set)
SYM(lh_memory_std_set):
    test D, D
    jz invalid_pointer
    lea rax, [D+N]
%ifidn __OUTPUT_FORMAT__,win64
    movzx r11d, dl
%else
    movzx r11d, sil
%endif
    cmp N, 1
    jbe .set_tiny1
    cmp N, 8
    jae .set_atleast8
    cmp N, 4
    jne .set_below8
    imul r11d, 0x01010101
    mov [D], r11d
    ret
.set_atleast8:
    cmp N, 16
    jae .set_broadcast
    mov r10, 0x0101010101010101
    imul r11, r10
    mov [D], r11
    mov [D+N-8], r11
    ret
.set_below8:
    imul r11d, 0x01010101
    jmp .set_tiny4
.set_broadcast:
    cmp N, 64
    jb .set_sse_broadcast
    cmp byte [avx2_kind], 2
    je .set_kind
    cmp byte [avx2_kind], 1
    je .set_sse_broadcast
    cmp N, 256
    jb .set_sse_broadcast
    call probe_avx2
    lea rax, [D+N]
    cmp byte [avx2_kind], 2
    jne .set_sse_broadcast
.set_kind:
    vmovd xmm0, r11d
    vpbroadcastb ymm0, xmm0
    cmp N, 128
    jbe .set_avx_tail
    cmp N, 256
    jb .set_avx
    cmp N, 512
    ja .set_large
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm0
    vmovdqu [D+64], ymm0
    vmovdqu [D+96], ymm0
    vmovdqu [D+128], ymm0
    vmovdqu [D+160], ymm0
    vmovdqu [D+192], ymm0
    vmovdqu [D+224], ymm0
    cmp N, 256
    je .set_medium_done
    lea D, [D+N-256]
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm0
    vmovdqu [D+64], ymm0
    vmovdqu [D+96], ymm0
    vmovdqu [D+128], ymm0
    vmovdqu [D+160], ymm0
    vmovdqu [D+192], ymm0
    vmovdqu [D+224], ymm0
.set_medium_done:
    vzeroupper
    ret
.set_large:
    cmp N, 1024
    jb .set_avx
    mov r10, D
    and r10d, 31
    jz .set_avx
    vmovdqu [D], ymm0
    neg r10
    add r10, 32
    add D, r10
    sub N, r10
.set_avx:
    cmp N, 128
    jb .set_avx_tail
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm0
    vmovdqu [D+64], ymm0
    vmovdqu [D+96], ymm0
    add D, 128
    sub N, 128
    jmp .set_avx
.set_avx_tail:
    cmp N, 32
    jb .set_avx_small
    cmp N, 64
    ja .set_avx128
    vmovdqu [D], ymm0
    vmovdqu [D+N-32], ymm0
    vzeroupper
    ret
.set_avx128:
    vmovdqu [D], ymm0
    vmovdqu [D+32], ymm0
    vmovdqu [D+N-64], ymm0
    vmovdqu [D+N-32], ymm0
    vzeroupper
    ret
.set_avx_small:
    vzeroupper
    jmp .set_small
.set_sse_broadcast:
    imul r11d, 0x01010101
    movd xmm0, r11d
    pshufd xmm0, xmm0, 0
.set_small:
    cmp N, 16
    jb .set_tiny
    cmp N, 32
    ja .set_small64
    movdqu [D], xmm0
    movdqu [D+N-16], xmm0
    ret
.set_small64:
    cmp N, 64
    ja .set_loop
    movdqu [D], xmm0
    movdqu [D+16], xmm0
    movdqu [D+N-32], xmm0
    movdqu [D+N-16], xmm0
    ret
.set_tiny:
    movq r11, xmm0
    cmp N, 8
    jb .set_tiny4
    mov [D], r11
    mov [D+N-8], r11
    ret
.set_tiny4:
    cmp N, 4
    jb .set_tiny2
    mov [D], r11d
    mov [D+N-4], r11d
    ret
.set_tiny2:
    cmp N, 2
    jb .set_tiny1
    mov [D], r11w
    mov [D+N-2], r11w
    ret
.set_tiny1:
    test N, N
    jz .set_done
    mov [D], r11b
    ret
.set_loop:
    cmp N, 64
    jb .set_vector
    movdqu [D], xmm0
    movdqu [D+16], xmm0
    movdqu [D+32], xmm0
    movdqu [D+48], xmm0
    add D, 64
    sub N, 64
    jmp .set_loop
.set_vector:
    jmp .set_small
.set_done:
    ret

align 16
global SYM(lh_memory_std_fill_words)
SYM(lh_memory_std_fill_words):
    lea rax, [D+N]
    mov r11, S
.fill_head:
    test N, N
    jz .fill_done
    test D, 7
    jz .fill_word
    mov [D], r11b
    inc D
    dec N
    jmp .fill_head
.fill_word:
    cmp N, 8
    jb .fill_tail
    mov [D], r11
    add D, 8
    sub N, 8
    jmp .fill_word
.fill_tail:
    test N, N
    jz .fill_done
    mov [D], r11b
    inc D
    dec N
    jmp .fill_tail
.fill_done:
    ret

align 16
global SYM(lh_memory_std_xor)
SYM(lh_memory_std_xor):
%ifidn __OUTPUT_FORMAT__,win64
    %define X r8
    %define Z r9
%else
    %define X rdx
    %define Z rcx
%endif
    test D, D
    jz invalid_pointer
    test S, S
    jz invalid_pointer
    test X, X
    jz invalid_pointer
    lea rax, [D+Z]
.xor_vector:
    cmp Z, 16
    jb .xor_byte
    movdqu xmm0, [S]
    movdqu xmm1, [X]
    pxor xmm0, xmm1
    movdqu [D], xmm0
    add D, 16
    add S, 16
    add X, 16
    sub Z, 16
    jmp .xor_vector
.xor_byte:
    test Z, Z
    jz .xor_done
    mov r11b, [S]
    xor r11b, [X]
    mov [D], r11b
    inc D
    inc S
    inc X
    dec Z
    jmp .xor_byte
.xor_done:
    ret
%undef X
%undef Z

align 16
global SYM(lh_memory_std_compare)
SYM(lh_memory_std_compare):
    xor eax, eax
    test N, N
    jz .cmp_done
    test D, D
    jz invalid_pointer
    test S, S
    jz invalid_pointer
    cmp N, 32
    jb .cmp_vector
    cmp byte [avx2_kind], 0
    jne .cmp_kind
    cmp N, 256
    jb .cmp_vector
    call probe_avx2
    xor eax, eax
.cmp_kind:
    cmp byte [avx2_kind], 2
    jne .cmp_vector
    cmp N, 128
    jbe .cmp_medium
    cmp N, 16384
    jae .cmp_stream
    cmp N, 4096
    jb .cmp_avx
    mov r10, D
    or r10, S
    test r10b, 31
    jnz .cmp_stream
    jmp .cmp_avx
.cmp_medium:
    cmp N, 64
    jbe .cmp_medium_two
    ; The first and last 64-byte spans cover the entire 65..128-byte
    ; range. Their overlap is read-only. Reduce the four masks in parallel,
    ; then identify the first mismatch in address order only on a hit.
    vmovdqu ymm0, [D]
    vmovdqu ymm1, [D+32]
    vmovdqu ymm2, [D+N-64]
    vmovdqu ymm3, [D+N-32]
    vpcmpeqb ymm0, ymm0, [S]
    vpcmpeqb ymm1, ymm1, [S+32]
    vpcmpeqb ymm2, ymm2, [S+N-64]
    vpcmpeqb ymm3, ymm3, [S+N-32]
    vpand ymm4, ymm0, ymm1
    vpand ymm5, ymm2, ymm3
    vpand ymm4, ymm4, ymm5
    vpmovmskb r11d, ymm4
    cmp r11d, -1
    je .cmp_avx_finish
    vpmovmskb r11d, ymm0
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
    vpmovmskb r11d, ymm1
    not r11d
    test r11d, r11d
    jnz .cmp_medium_second_hit
    lea D, [D+N-64]
    vpmovmskb r11d, ymm2
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
    add D, 32
    vpmovmskb r11d, ymm3
    not r11d
    jmp .cmp_avx_hit
.cmp_medium_second_hit:
    add D, 32
    jmp .cmp_avx_hit
.cmp_medium_two:
    vmovdqu ymm0, [D]
    vpcmpeqb ymm0, ymm0, [S]
    vpmovmskb r11d, ymm0
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
    lea D, [D+N-32]
    lea S, [S+N-32]
    vmovdqu ymm0, [D]
    vpcmpeqb ymm0, ymm0, [S]
    vpmovmskb r11d, ymm0
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
    jmp .cmp_avx_finish
align 16
.cmp_stream:
    ; Long spans are commonly limited by memory latency. Keep all four
    ; masks independent, avoiding a serial vector reduction and speculative
    ; prefetch traffic. Check in source order for the first differing byte.
    cmp N, 128
    jb .cmp_avx_32
    vmovdqu ymm0, [D]
    vpcmpeqb ymm0, ymm0, [S]
    vpmovmskb r9d, ymm0
    vmovdqu ymm1, [D+32]
    vpcmpeqb ymm1, ymm1, [S+32]
    vpmovmskb r10d, ymm1
    vmovdqu ymm2, [D+64]
    vpcmpeqb ymm2, ymm2, [S+64]
    vpmovmskb r11d, ymm2
    vmovdqu ymm3, [D+96]
    vpcmpeqb ymm3, ymm3, [S+96]
    vpmovmskb eax, ymm3
    cmp r9d, -1
    jne .cmp_stream_hit0
    cmp r10d, -1
    jne .cmp_stream_hit1
    cmp r11d, -1
    jne .cmp_stream_hit2
    cmp eax, -1
    jne .cmp_stream_hit3
    add D, 128
    add S, 128
    sub N, 128
    jmp .cmp_stream
.cmp_stream_hit0:
    mov r11d, r9d
    not r11d
    jmp .cmp_avx_hit
.cmp_stream_hit1:
    add D, 32
    mov r11d, r10d
    not r11d
    jmp .cmp_avx_hit
.cmp_stream_hit2:
    add D, 64
    not r11d
    jmp .cmp_avx_hit
.cmp_stream_hit3:
    add D, 96
    mov r11d, eax
    not r11d
    jmp .cmp_avx_hit
.cmp_avx:
    cmp N, 128
    jb .cmp_avx_32
    vmovdqu ymm0, [D]
    vmovdqu ymm1, [D+32]
    vmovdqu ymm2, [D+64]
    vmovdqu ymm3, [D+96]
    vpcmpeqb ymm0, ymm0, [S]
    vpcmpeqb ymm1, ymm1, [S+32]
    vpcmpeqb ymm2, ymm2, [S+64]
    vpcmpeqb ymm3, ymm3, [S+96]
    vpand ymm4, ymm0, ymm1
    vpand ymm5, ymm2, ymm3
    vpand ymm4, ymm4, ymm5
    vpmovmskb r11d, ymm4
    cmp r11d, -1
    jne .cmp_block_hit
    add D, 128
    add S, 128
    sub N, 128
    jmp .cmp_avx
.cmp_block_hit:
    vpmovmskb r11d, ymm0
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
    add D, 32
    vpmovmskb r11d, ymm1
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
    add D, 32
    vpmovmskb r11d, ymm2
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
    add D, 32
    vpmovmskb r11d, ymm3
    not r11d
    jmp .cmp_avx_hit
.cmp_avx_32:
    cmp N, 32
    jb .cmp_avx_tail
    jmp .cmp_medium
.cmp_avx_hit:
    bsf r11d, r11d
    lea rax, [D+r11]
    vzeroupper
    ret
.cmp_avx_tail:
    test N, N
    jz .cmp_avx_finish
    lea D, [D+N-32]
    lea S, [S+N-32]
    vmovdqu ymm0, [D]
    vpcmpeqb ymm0, ymm0, [S]
    vpmovmskb r11d, ymm0
    not r11d
    test r11d, r11d
    jnz .cmp_avx_hit
.cmp_avx_finish:
    xor eax, eax
    vzeroupper
    ret
    vzeroupper
.cmp_vector:
    cmp N, 64
    jb .cmp_vector16
    movdqu xmm0, [D]
    movdqu xmm1, [D+16]
    movdqu xmm2, [D+32]
    movdqu xmm3, [D+48]
    movdqu xmm4, [S]
    pcmpeqb xmm0, xmm4
    movdqu xmm4, [S+16]
    pcmpeqb xmm1, xmm4
    movdqu xmm4, [S+32]
    pcmpeqb xmm2, xmm4
    movdqu xmm4, [S+48]
    pcmpeqb xmm3, xmm4
    movdqa xmm4, xmm0
    pand xmm4, xmm1
    pand xmm4, xmm2
    pand xmm4, xmm3
    pmovmskb r11d, xmm4
    cmp r11d, 0xffff
    jne .cmp_block16_hit
    add D, 64
    add S, 64
    sub N, 64
    jmp .cmp_vector
.cmp_block16_hit:
    pmovmskb r11d, xmm0
    xor r11d, 0xffff
    jnz .cmp_lane
    add D, 16
    pmovmskb r11d, xmm1
    xor r11d, 0xffff
    jnz .cmp_lane
    add D, 16
    pmovmskb r11d, xmm2
    xor r11d, 0xffff
    jnz .cmp_lane
    add D, 16
    pmovmskb r11d, xmm3
    xor r11d, 0xffff
    jmp .cmp_lane
.cmp_vector16:
    cmp N, 16
    jb .cmp_byte
    movdqu xmm0, [D]
    movdqu xmm1, [S]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    xor r11d, 0xffff
    jnz .cmp_lane
    add D, 16
    add S, 16
    sub N, 16
    jmp .cmp_vector
.cmp_lane:
    bsf r11d, r11d
    lea rax, [D+r11]
    ret
.cmp_byte:
    cmp N, 8
    jb .cmp_tail4
    mov r11, [D]
    xor r11, [S]
    jnz .cmp_word_hit
    add D, 8
    add S, 8
    sub N, 8
.cmp_tail4:
    cmp N, 4
    jb .cmp_tail2
    mov r11d, [D]
    xor r11d, [S]
    jnz .cmp_word_hit
    add D, 4
    add S, 4
    sub N, 4
.cmp_tail2:
    cmp N, 2
    jb .cmp_tail1
    movzx r11d, word [D]
    xor r11w, [S]
    jnz .cmp_word_hit
    add D, 2
    add S, 2
    sub N, 2
.cmp_tail1:
    test N, N
    jz .cmp_done
    mov r11b, [D]
    cmp r11b, [S]
    jne .cmp_hit
    ret
.cmp_word_hit:
    bsf r11, r11
    shr r11, 3
    lea rax, [D+r11]
    ret
.cmp_hit:
    mov rax, D
.cmp_done:
    ret

align 16
global SYM(lh_memory_std_rcompare)
SYM(lh_memory_std_rcompare):
    xor eax, eax
    test N, N
    jz .rcmp_done
    test D, D
    jz invalid_pointer
    test S, S
    jz invalid_pointer
    add D, N
    add S, N
    cmp N, 32
    jb .rcmp_vector
    cmp byte [avx2_kind], 0
    jne .rcmp_kind
    cmp N, 256
    jb .rcmp_vector
    call probe_avx2
    xor eax, eax
.rcmp_kind:
    cmp byte [avx2_kind], 2
    jne .rcmp_vector
.rcmp_avx:
    cmp N, 128
    jb .rcmp_avx_32
    sub D, 128
    sub S, 128
    vmovdqu ymm0, [D]
    vmovdqu ymm1, [D+32]
    vmovdqu ymm2, [D+64]
    vmovdqu ymm3, [D+96]
    vpcmpeqb ymm0, ymm0, [S]
    vpcmpeqb ymm1, ymm1, [S+32]
    vpcmpeqb ymm2, ymm2, [S+64]
    vpcmpeqb ymm3, ymm3, [S+96]
    vpand ymm4, ymm0, ymm1
    vpand ymm5, ymm2, ymm3
    vpand ymm4, ymm4, ymm5
    vpmovmskb r11d, ymm4
    cmp r11d, -1
    jne .rcmp_block_hit
    sub N, 128
    jmp .rcmp_avx
.rcmp_block_hit:
    add D, 96
    vpmovmskb r11d, ymm3
    not r11d
    test r11d, r11d
    jnz .rcmp_avx_hit
    sub D, 32
    vpmovmskb r11d, ymm2
    not r11d
    test r11d, r11d
    jnz .rcmp_avx_hit
    sub D, 32
    vpmovmskb r11d, ymm1
    not r11d
    test r11d, r11d
    jnz .rcmp_avx_hit
    sub D, 32
    vpmovmskb r11d, ymm0
    not r11d
    jmp .rcmp_avx_hit
.rcmp_avx_32:
    cmp N, 32
    jb .rcmp_avx_tail
    sub D, 32
    sub S, 32
    vmovdqu ymm0, [D]
    vmovdqu ymm1, [S]
    vpcmpeqb ymm0, ymm0, ymm1
    vpmovmskb r11d, ymm0
    not r11d
    test r11d, r11d
    jnz .rcmp_avx_hit
    sub N, 32
    jmp .rcmp_avx
.rcmp_avx_hit:
    bsr r11d, r11d
    lea rax, [D+r11]
    vzeroupper
    ret
.rcmp_avx_tail:
    test N, N
    jz .rcmp_avx_finish
    sub D, N
    sub S, N
    vmovdqu ymm0, [D]
    vpcmpeqb ymm0, ymm0, [S]
    vpmovmskb r11d, ymm0
    not r11d
    test r11d, r11d
    jnz .rcmp_avx_hit
.rcmp_avx_finish:
    xor eax, eax
    vzeroupper
    ret
    vzeroupper
.rcmp_vector:
    cmp N, 16
    jb .rcmp_byte
    sub D, 16
    sub S, 16
    movdqu xmm0, [D]
    movdqu xmm1, [S]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    xor r11d, 0xffff
    jnz .rcmp_lane
    sub N, 16
    jmp .rcmp_vector
.rcmp_lane:
    bsr r11d, r11d
    lea rax, [D+r11]
    ret
.rcmp_byte:
    cmp N, 8
    jb .rcmp_tail4
    sub D, 8
    sub S, 8
    mov r11, [D]
    xor r11, [S]
    jnz .rcmp_word_hit
    sub N, 8
.rcmp_tail4:
    cmp N, 4
    jb .rcmp_tail2
    sub D, 4
    sub S, 4
    mov r11d, [D]
    xor r11d, [S]
    jnz .rcmp_word_hit
    sub N, 4
.rcmp_tail2:
    cmp N, 2
    jb .rcmp_tail1
    sub D, 2
    sub S, 2
    movzx r11d, word [D]
    xor r11w, [S]
    jnz .rcmp_word_hit
    sub N, 2
.rcmp_tail1:
    test N, N
    jz .rcmp_done
    dec D
    dec S
    mov r11b, [D]
    cmp r11b, [S]
    jne .rcmp_hit
    ret
.rcmp_word_hit:
    bsr r11, r11
    shr r11, 3
    lea rax, [D+r11]
    ret
.rcmp_hit:
    mov rax, D
.rcmp_done:
    ret

; find/rfind: lhs, lhs_size, rhs, rhs_size. Offsets are bounded by the
; last possible match. Distinct from unbounded sentinel scans and case folding.
%ifidn __OUTPUT_FORMAT__,win64
    %define H rcx
    %define L rdx
    %define P r8
    %define M r9
%else
    %define H rdi
    %define L rsi
    %define P rdx
    %define M rcx
%endif
align 16
global SYM(lh_memory_std_find)
SYM(lh_memory_std_find):
    test L, L
    jz .check_needle
    test H, H
    jz invalid_pointer
.check_needle:
    test M, M
    jz .empty_needle
    test P, P
    jz invalid_pointer
    cmp L, M
    jb .not_found
    sub L, M
    jz .one_candidate
    cmp L, 15
    jb .scalar_candidate
    movzx r11d, byte [P]
    movd xmm1, r11d
    punpcklbw xmm1, xmm1
    punpcklwd xmm1, xmm1
    pshufd xmm1, xmm1, 0
align 16
.find_candidate:
    cmp L, 63
    jb .find_vector32
    ; A first-byte filter over 64 possible starting positions. Reduce
    ; the four masks in parallel; the common no-hit path needs only one
    ; vector-to-integer extraction.
    movdqu xmm0, [H]
    movdqu xmm2, [H+16]
    movdqu xmm3, [H+32]
    movdqu xmm4, [H+48]
    pcmpeqb xmm0, xmm1
    pcmpeqb xmm2, xmm1
    pcmpeqb xmm3, xmm1
    pcmpeqb xmm4, xmm1
    movdqa xmm5, xmm0
    por xmm5, xmm2
    por xmm5, xmm3
    por xmm5, xmm4
    pmovmskb r11d, xmm5
    test r11d, r11d
    jnz .find_vector64_hit
    add H, 64
    sub L, 64
    jb .not_found
    cmp L, 15
    jae .find_candidate
    mov r10, 15
    sub r10, L
    sub H, r10
    mov L, 15
    jmp .find_vector16
.find_vector64_hit:
    pmovmskb r11d, xmm0
    test r11d, r11d
    jnz .find_vector_hit
    add H, 16
    sub L, 16
    pmovmskb r11d, xmm2
    test r11d, r11d
    jnz .find_vector_hit
    add H, 16
    sub L, 16
    pmovmskb r11d, xmm3
    test r11d, r11d
    jnz .find_vector_hit
    add H, 16
    sub L, 16
    pmovmskb r11d, xmm4
    jmp .find_vector_hit
.find_vector32:
    cmp L, 31
    jb .find_vector16
    movdqu xmm0, [H]
    movdqu xmm2, [H+16]
    pcmpeqb xmm0, xmm1
    pcmpeqb xmm2, xmm1
    pmovmskb r11d, xmm0
    pmovmskb r10d, xmm2
    shl r10d, 16
    or r11d, r10d
    jnz .find_vector_hit
    add H, 32
    sub L, 32
    jb .not_found
    cmp L, 15
    jae .find_candidate
    mov r10, 15
    sub r10, L
    sub H, r10
    mov L, 15
    jmp .find_vector16
.find_vector16:
    cmp L, 15
    jb .scalar_candidate
    movdqu xmm0, [H]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    test r11d, r11d
    jz .skip_vector
.find_vector_hit:
    bsf r11d, r11d
    add H, r11
    sub L, r11
    jmp .matched_first
.skip_vector:
    add H, 16
    sub L, 16
    ; A vector used all sixteen remaining candidates at L=15.
    jb .not_found
    cmp L, 15
    jae .find_candidate
    mov r10, 15
    sub r10, L
    sub H, r10
    mov L, 15
    jmp .find_vector16
.one_candidate:
    cmp M, 1
    jne .scalar_candidate
    mov r11b, [H]
    cmp r11b, [P]
    je .found
    jmp .not_found
.scalar_candidate:
    cmp M, 4
    je .short4
    cmp M, 1
    jne .ordinary_scalar
    cmp L, 3
    je .four_bytes
    cmp L, 7
    jb .ordinary_scalar
    movzx r11d, byte [P]
    movd xmm1, r11d
    punpcklbw xmm1, xmm1
    pshuflw xmm1, xmm1, 0
    movq xmm0, [H]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    and r11d, 255
    jnz .small_byte_hit
    lea H, [H+L-7]
    movq xmm0, [H]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    and r11d, 255
    jz .not_found
    jmp .small_byte_hit
.four_bytes:
    movzx r11d, byte [P]
    imul r11d, 0x01010101
    movd xmm1, r11d
    movd xmm0, [H]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    and r11d, 15
    jz .not_found
.small_byte_hit:
    bsf r11d, r11d
    lea rax, [H+r11]
    ret
.short4:
    mov r11d, [P]
.short4_four:
    cmp L, 3
    jb .short4_loop
    cmp r11d, [H]
    je .found
    cmp r11d, [H+1]
    je .short4_hit1
    cmp r11d, [H+2]
    je .short4_hit2
    cmp r11d, [H+3]
    je .short4_hit3
    add H, 4
    sub L, 4
    jb .not_found
    jmp .short4_four
.short4_hit3:
    lea rax, [H+3]
    ret
.short4_hit2:
    lea rax, [H+2]
    ret
.short4_hit1:
    lea rax, [H+1]
    ret
.short4_loop:
    cmp r11d, [H]
    je .found
    test L, L
    jz .not_found
    inc H
    dec L
    jmp .short4_loop
.ordinary_scalar:
    mov r11b, [H]
    cmp r11b, [P]
    jne .find_next
.matched_first:
    cmp M, 1
    je .found
    cmp M, 2
    je .match2
    cmp M, 4
    je .match4
    cmp M, 8
    je .match8
    jmp .match_general
.match2:
    movzx r11d, word [H]
    cmp r11w, [P]
    je .found
    jmp .find_next
.match4:
    mov r11d, [H]
    cmp r11d, [P]
    je .found
    jmp .find_next
.match8:
    mov r11, [H]
    cmp r11, [P]
    je .found
    jmp .find_next
.match_general:
    mov r10, 1
.find_words:
    mov rax, M
    sub rax, r10
    cmp rax, 8
    jb .find_bytes
    mov r11, [H+r10]
    cmp r11, [P+r10]
    jne .find_next
    add r10, 8
    jmp .find_words
.find_bytes:
    cmp r10, M
    jae .found
    mov r11b, [H+r10]
    cmp r11b, [P+r10]
    jne .find_next
    inc r10
    jmp .find_bytes
.find_next:
    test L, L
    jz .not_found
    inc H
    dec L
    jmp .find_candidate
.empty_needle:
.found:
    mov rax, H
    ret
.not_found:
    xor eax, eax
    ret

align 16
global SYM(lh_memory_std_rfind)
SYM(lh_memory_std_rfind):
    test L, L
    jz .check_needle
    test H, H
    jz invalid_pointer
.check_needle:
    test M, M
    jz .empty_needle
    test P, P
    jz invalid_pointer
    cmp L, M
    jb .not_found
    sub L, M
    add H, L
    cmp L, 15
    jb .scalar_candidate
    movzx r11d, byte [P]
    movd xmm1, r11d
    punpcklbw xmm1, xmm1
    punpcklwd xmm1, xmm1
    pshufd xmm1, xmm1, 0
.find_candidate:
    cmp L, 31
    jb .find_vector16
    movdqu xmm0, [H-31]
    movdqu xmm2, [H-15]
    pcmpeqb xmm0, xmm1
    pcmpeqb xmm2, xmm1
    pmovmskb r11d, xmm0
    pmovmskb r10d, xmm2
    shl r10d, 16
    or r11d, r10d
    jz .skip32
    bsr r11d, r11d
    sub H, 31
    add H, r11
    sub L, 31
    add L, r11
    jmp .matched_first
.skip32:
    sub H, 32
    sub L, 32
    jb .not_found
    cmp L, 15
    jae .find_candidate
    mov r10, 15
    sub r10, L
    add H, r10
    mov L, 15
    jmp .find_vector16
.find_vector16:
    cmp L, 15
    jb .scalar_candidate
    movdqu xmm0, [H-15]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    test r11d, r11d
    jz .skip_vector
    bsr r11d, r11d
    sub H, 15
    add H, r11
    sub L, 15
    add L, r11
    jmp .matched_first
.skip_vector:
    sub H, 16
    sub L, 16
    jb .not_found
    cmp L, 15
    jae .find_candidate
    mov r10, 15
    sub r10, L
    add H, r10
    mov L, 15
    jmp .find_vector16
.scalar_candidate:
    cmp M, 4
    je .short4
    cmp M, 1
    jne .ordinary_scalar
    cmp L, 7
    jb .ordinary_scalar
    movzx r11d, byte [P]
    movd xmm1, r11d
    punpcklbw xmm1, xmm1
    pshuflw xmm1, xmm1, 0
    sub H, 7
    movq xmm0, [H]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    and r11d, 255
    jnz .small_byte_hit
    sub H, L
    add H, 7
    movq xmm0, [H]
    pcmpeqb xmm0, xmm1
    pmovmskb r11d, xmm0
    and r11d, 255
    jz .not_found
.small_byte_hit:
    bsr r11d, r11d
    lea rax, [H+r11]
    ret
.short4:
    mov r11d, [P]
.short4_four:
    cmp L, 3
    jb .short4_loop
    cmp r11d, [H]
    je .found
    cmp r11d, [H-1]
    je .short4_hit1
    cmp r11d, [H-2]
    je .short4_hit2
    cmp r11d, [H-3]
    je .short4_hit3
    sub H, 4
    sub L, 4
    jb .not_found
    jmp .short4_four
.short4_hit3:
    lea rax, [H-3]
    ret
.short4_hit2:
    lea rax, [H-2]
    ret
.short4_hit1:
    lea rax, [H-1]
    ret
.short4_loop:
    cmp r11d, [H]
    je .found
    test L, L
    jz .not_found
    dec H
    dec L
    jmp .short4_loop
.ordinary_scalar:
    mov r11b, [H]
    cmp r11b, [P]
    jne .find_next
.matched_first:
    cmp M, 1
    je .found
    cmp M, 2
    je .match2
    cmp M, 4
    je .match4
    cmp M, 8
    je .match8
    jmp .match_general
.match2:
    movzx r11d, word [H]
    cmp r11w, [P]
    je .found
    jmp .find_next
.match4:
    mov r11d, [H]
    cmp r11d, [P]
    je .found
    jmp .find_next
.match8:
    mov r11, [H]
    cmp r11, [P]
    je .found
    jmp .find_next
.match_general:
    mov r10, 1
.find_words:
    mov rax, M
    sub rax, r10
    cmp rax, 8
    jb .find_bytes
    mov r11, [H+r10]
    cmp r11, [P+r10]
    jne .find_next
    add r10, 8
    jmp .find_words
.find_bytes:
    cmp r10, M
    jae .found
    mov r11b, [H+r10]
    cmp r11b, [P+r10]
    jne .find_next
    inc r10
    jmp .find_bytes
.find_next:
    test L, L
    jz .not_found
    dec H
    dec L
    jmp .find_candidate
.empty_needle:
.found:
    mov rax, H
    ret
.not_found:
    xor eax, eax
    ret
%undef H
%undef L
%undef P
%undef M

%ifidn __OUTPUT_FORMAT__,elf64
section .note.GNU-stack noalloc noexec nowrite progbits
%endif

%ifidn __OUTPUT_FORMAT__,win64
section .xdata rdata align=4
probe_unwind:
    db 1, probe_prologue_end-probe_avx2, 1, 0
    db probe_prologue_end-probe_avx2, 0x30
    dw 0
section .pdata rdata align=4
    dd probe_avx2 wrt ..imagebase
    dd probe_end wrt ..imagebase
    dd probe_unwind wrt ..imagebase
%endif
