    CALL    MainSetup
InternalLoop:
    CALL    ClearScreen
    CALL    MainLoop
    PUSH    INPUT_SHUTDOWN
    CALL    CheckUserInput
    JZE     $A, 1
    JMP     MainExit
    INT     #6
    JMP     InternalLoop

MainExit:
    HLT

CheckUserInput:
    POP     $I      ; Saving the return address
    POP     $X
    INT     INT_CHECK_INPUT
    POP     $A      ; Saving the result in A
    PUSH    $I
    RET

ClearScreen:
    POP     $I
    MOV     $X, SCREEN_COLOR
    INT     INT_CLEAR_SCREEN
    PUSH    $I
    RET
