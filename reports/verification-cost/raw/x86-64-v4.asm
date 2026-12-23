0000000000000000 <unique_row_pass>:
       0:	push   %r14
       2:	mov    %r9,%r14
       5:	push   %r13
       7:	mov    %rdi,%r13
       a:	push   %r12
       c:	mov    %rcx,%r12
       f:	push   %rbp
      10:	mov    %edx,%ebp
      12:	push   %rbx
      13:	mov    %esi,%ebx
      15:	sub    $0x10,%rsp
      19:	test   %esi,%esi
      1b:	jle    108 <unique_row_pass+0x108>
      21:	mov    %esi,%edx
      23:	mov    %r8,%rdi
      26:	xor    %esi,%esi
      28:	vmovsd %xmm0,0x8(%rsp)
      2e:	shl    $0x3,%rdx
      32:	call   37 <unique_row_pass+0x37>
      37:	test   %ebp,%ebp
      39:	vmovsd 0x8(%rsp),%xmm0
      3f:	movslq %ebx,%rdi
      42:	mov    %rax,%r8
      45:	js     c8 <unique_row_pass+0xc8>
      4b:	movslq %ebx,%rdi
      4e:	movslq %ebp,%rax
      51:	mov    %r13,%rdx
      54:	xor    %ecx,%ecx
      56:	imul   %rdi,%rax
      5a:	lea    0x0(,%rdi,8),%r9
      62:	vmovsd 0x0(%rip),%xmm3        # 6a <unique_row_pass+0x6a>
      6a:	lea    0x0(%r13,%rax,8),%r10
      6f:	nop
      70:	mov    %ecx,%esi
      72:	vmovapd %xmm3,%xmm2
      76:	cmp    %ecx,%ebp
      78:	jle    80 <unique_row_pass+0x80>
      7a:	vmovsd (%r10,%rcx,8),%xmm2
      80:	mov    %rcx,%rax
      83:	cmp    %esi,%ebx
      85:	jle    b9 <unique_row_pass+0xb9>
      87:	data16 cs nopw 0x0(%rax,%rax,1)
      92:	data16 cs nopw 0x0(%rax,%rax,1)
      9d:	nopl   (%rax)
      a0:	vmulsd (%rdx,%rax,8),%xmm2,%xmm1
      a5:	vaddsd (%r8,%rax,8),%xmm1,%xmm1
      ab:	vmovsd %xmm1,(%r8,%rax,8)
      b1:	add    $0x1,%rax
      b5:	cmp    %eax,%ebx
      b7:	jg     a0 <unique_row_pass+0xa0>
      b9:	add    $0x1,%rcx
      bd:	add    %r9,%rdx
      c0:	cmp    %ecx,%ebp
      c2:	jge    70 <unique_row_pass+0x70>
      c4:	test   %ebx,%ebx
      c6:	jle    fb <unique_row_pass+0xfb>
      c8:	lea    0x0(,%rdi,8),%rdx
      d0:	xor    %eax,%eax
      d2:	data16 cs nopw 0x0(%rax,%rax,1)
      dd:	nopl   (%rax)
      e0:	vmulsd (%r8,%rax,1),%xmm0,%xmm1
      e6:	vsubsd (%r12,%rax,1),%xmm1,%xmm1
      ec:	vmovsd %xmm1,(%r14,%rax,1)
      f2:	add    $0x8,%rax
      f6:	cmp    %rdx,%rax
      f9:	jne    e0 <unique_row_pass+0xe0>
      fb:	add    $0x10,%rsp
      ff:	pop    %rbx
     100:	pop    %rbp
     101:	pop    %r12
     103:	pop    %r13
     105:	pop    %r14
     107:	ret
     108:	test   %edx,%edx
     10a:	jns    4b <unique_row_pass+0x4b>
     110:	jmp    fb <unique_row_pass+0xfb>
