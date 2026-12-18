; RobRush direct syscall stub — MASM, x64 only.
;
; Windows x64 syscall ABI:
;   arg1 = r10 (moved from rcx by the stub)
;   arg2 = rdx
;   arg3 = r8
;   arg4 = r9
;   arg5 = [rsp+28h]  (32 bytes shadow + 8 return address = 28h)
;   arg6 = [rsp+30h]
;   SSN  = eax

.code

public RobRushSyscallDirect

RobRushSyscallDirect proc
    mov     r10, rcx
    mov     eax, dword ptr [rsp+38h]
    syscall
    ret
RobRushSyscallDirect endp

end
