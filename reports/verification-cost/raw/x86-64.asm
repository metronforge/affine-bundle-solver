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
      1c:	jle    10d <unique_row_pass+0x10d>
      22:	mov    %esi,%edx
      24:	mov    %r8,%rdi
      27:	xor    %esi,%esi
      29:	movsd  %xmm0,0x8(%rsp)
      2f:	shl    $0x3,%rdx
      33:	call   38 <unique_row_pass+0x38>
      38:	test   %r12d,%r12d
      3b:	movsd  0x8(%rsp),%xmm0
      41:	movslq %ebp,%rdi
      44:	mov    %rax,%r8
      47:	js     cd <unique_row_pass+0xcd>
      4d:	movslq %ebp,%rdi
      50:	movslq %r12d,%rax
      53:	movsd  0x0(%rip),%xmm3        # 5b <unique_row_pass+0x5b>
      5b:	xor    %ecx,%ecx
      5d:	imul   %rdi,%rax
      61:	lea    0x0(,%rdi,8),%r9
      69:	mov    %rbx,%rdx
      6c:	lea    (%rbx,%rax,8),%r10
      70:	mov    %ecx,%esi
      72:	movapd %xmm3,%xmm2
      76:	cmp    %ecx,%r12d
      79:	jle    81 <unique_row_pass+0x81>
      7b:	movsd  (%r10,%rcx,8),%xmm2
      81:	mov    %rcx,%rax
      84:	cmp    %esi,%ebp
      86:	jle    bd <unique_row_pass+0xbd>
      88:	data16 cs nopw 0x0(%rax,%rax,1)
      93:	data16 cs nopw 0x0(%rax,%rax,1)
      9e:	xchg   %ax,%ax
      a0:	movsd  (%rdx,%rax,8),%xmm1
      a5:	mulsd  %xmm2,%xmm1
      a9:	addsd  (%r8,%rax,8),%xmm1
      af:	movsd  %xmm1,(%r8,%rax,8)
      b5:	add    $0x1,%rax
      b9:	cmp    %eax,%ebp
      bb:	jg     a0 <unique_row_pass+0xa0>
      bd:	add    $0x1,%rcx
      c1:	add    %r9,%rdx
      c4:	cmp    %ecx,%r12d
      c7:	jge    70 <unique_row_pass+0x70>
      c9:	test   %ebp,%ebp
      cb:	jle    100 <unique_row_pass+0x100>
      cd:	lea    0x0(,%rdi,8),%rdx
      d5:	xor    %eax,%eax
      d7:	nopw   0x0(%rax,%rax,1)
      e0:	movsd  (%r8,%rax,1),%xmm1
      e6:	mulsd  %xmm0,%xmm1
      ea:	subsd  0x0(%r13,%rax,1),%xmm1
      f1:	movsd  %xmm1,(%r14,%rax,1)
      f7:	add    $0x8,%rax
      fb:	cmp    %rax,%rdx
      fe:	jne    e0 <unique_row_pass+0xe0>
     100:	add    $0x10,%rsp
     104:	pop    %rbx
     105:	pop    %rbp
     106:	pop    %r12
     108:	pop    %r13
     10a:	pop    %r14
     10c:	ret
     10d:	test   %edx,%edx
     10f:	jns    4d <unique_row_pass+0x4d>
     115:	jmp    100 <unique_row_pass+0x100>
