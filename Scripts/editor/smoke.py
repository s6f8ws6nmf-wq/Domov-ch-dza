import unreal

game_mode = unreal.load_class(None, "/Script/Panelak.PanelakGameMode")
if game_mode is None:
    raise RuntimeError("PanelakGameMode sa nenacital")
unreal.log("PANELAK_SMOKE_OK")
