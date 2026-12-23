0000000000000000 <unique_row_pass>:
       0:	push   %r14
       2:	mov    %r9,%r14
       5:	push   %r13
       7:	mov    %rcx,%r13
       a:	push   %r12
       c:	mov    %edx,%r12d
       f:	push   %rbp
      10:	mov    %esi,%ebp
      12:	push   %rbx
      13:	mov    %rdi,%rbx
      16:	sub    $0x10,%rsp
      1a:	test   %esi,%esi
      1c:	jle    109 <unique_row_pass+0x109>
      22:	mov    %esi,%edx
      24:	mov    %r8,%rdi
      27:	xor    %esi,%esi
      29:	vmovsd %xmm0,0x8(%rsp)
      2f:	shl    $0x3,%rdx
      33:	call   38 <unique_row_pass+0x38>
      38:	test   %r12d,%r12d
      3b:	vmovsd 0x8(%rsp),%xmm0
      41:	movslq %ebp,%rdi
      44:	mov    %rax,%r8
      47:	js     c9 <unique_row_pass+0xc9>
      4d:	movslq %ebp,%rdi
      50:	movslq %r12d,%rax
      53:	vmovsd 0x0(%rip),%xmm3        # 5b <unique_row_pass+0x5b>
      5b:	xor    %ecx,%ecx
      5d:	imul   %rdi,%rax
      61:	lea    0x0(,%rdi,8),%r9
      69:	mov    %rbx,%rdx
      6c:	lea    (%rbx,%rax,8),%r10
      70:	mov    %ecx,%esi
      72:	vmovapd %xmm3,%xmm2
      76:	cmp    %ecx,%r12d
      79:	jle    81 <unique_row_pass+0x81>
      7b:	vmovsd (%r10,%rcx,8),%xmm2
      81:	mov    %rcx,%rax
      84:	cmp    %esi,%ebp
      86:	jle    b9 <unique_row_pass+0xb9>
      88:	data16 cs nopw 0x0(%rax,%rax,1)
      93:	data16 cs nopw 0x0(%rax,%rax,1)
      9e:	xchg   %ax,%ax
      a0:	vmulsd (%rdx,%rax,8),%xmm2,%xmm1
      a5:	vaddsd (%r8,%rax,8),%xmm1,%xmm1
      ab:	vmovsd %xmm1,(%r8,%rax,8)
      b1:	add    $0x1,%rax
      b5:	cmp    %eax,%ebp
      b7:	jg     a0 <unique_row_pass+0xa0>
      b9:	add    $0x1,%rcx
      bd:	add    %r9,%rdx
      c0:	cmp    %ecx,%r12d
      c3:	jge    70 <unique_row_pass+0x70>
      c5:	test   %ebp,%ebp
      c7:	jle    fc <unique_row_pass+0xfc>
      c9:	lea    0x0(,%rdi,8),%rdx
      d1:	xor    %eax,%eax
      d3:	data16 cs nopw 0x0(%rax,%rax,1)
      de:	xchg   %ax,%ax
      e0:	vmulsd (%r8,%rax,1),%xmm0,%xmm1
      e6:	vsubsd 0x0(%r13,%rax,1),%xmm1,%xmm1
      ed:	vmovsd %xmm1,(%r14,%rax,1)
      f3:	add    $0x8,%rax
      f7:	cmp    %rdx,%rax
      fa:	jne    e0 <unique_row_pass+0xe0>
      fc:	add    $0x10,%rsp
     100:	pop    %rbx
     101:	pop    %rbp
     102:	pop    %r12
     104:	pop    %r13
     106:	pop    %r14
     108:	ret
     109:	test   %edx,%edx
     10b:	jns    4d <unique_row_pass+0x4d>
     111:	jmp    fc <unique_row_pass+0xfc>
