Scriptname TTOP_PlayerRef extends ReferenceAlias

; Legacy compatibility stub for saves upgrading mid-playthrough from OStim Prism v2.3.0 or older.

Event OnPlayerLoadGame()
    TTOP_MainController mainController = self.GetOwningQuest() as TTOP_MainController
    if (mainController)
        mainController.Cleanup()
    endif
EndEvent
