option casemap:none

.code

PUBLIC matrix_multiply_row_avx2
matrix_multiply_row_avx2 PROC
	xor rax, rax
	vbroadcastsd ymm0, xmm2

loop_start:
	cmp rax, r9
	jae loop_done

	vmovupd ymm1, YMMWORD PTR [rcx + rax*8]
	vmovupd ymm3, YMMWORD PTR [rdx + rax*8]
	vmulpd ymm1, ymm1, ymm0
	vaddpd ymm3, ymm3, ymm1
	vmovupd YMMWORD PTR [rdx + rax*8], ymm3

	add rax, 4
	jmp loop_start

loop_done:
	vzeroupper
	ret
matrix_multiply_row_avx2 ENDP

END
