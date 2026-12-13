ScriptName TTOP_MainController Extends Quest

; Legacy compatibility stub for saves upgrading mid-playthrough from OStim Prism v2.3.0 or older.
; All HUD bar hiding and OCum integration now run natively in OStimPrism.dll.
; This stub cleanly unregisters legacy events/timers and stops the quest.

Event OnInit()
    Cleanup()
EndEvent

Function Maintenance()
    Cleanup()
EndFunction

Function Cleanup()
    UnregisterForAllModEvents()
    UnregisterForUpdate()
    if (IsRunning())
        Stop()
    endif
EndFunction
