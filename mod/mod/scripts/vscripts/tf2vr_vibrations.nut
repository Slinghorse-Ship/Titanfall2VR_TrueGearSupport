global function TG_AddVibrationOption

// Use CircuitLord's existing VR settings footer. No replacement menu assets.
struct
{
    bool added = false
} tgMenu

void function TG_AddVibrationOption()
{
    if ( tgMenu.added || !( "TF2VRSettings" in uiGlobal.menus ) )
        return

    var menu = GetMenu( "TF2VRSettings" )
    AddMenuFooterOption( menu, BUTTON_X, "%[X_BUTTON|]% OpenXR Vibrations", "OpenXR Vibrations",
        TG_ToggleVibrations, TG_SettingsVisible, TG_VibrationLabel )
    tgMenu.added = true
}

bool function TG_SettingsVisible()
{
    return GetActiveMenu() == GetMenu( "TF2VRSettings" )
}

void function TG_VibrationLabel( InputDef data )
{
    string label = GetConVarBool( "tf2vr_truegear_openxr" ) ? "OpenXR Vibrations (On)" : "OpenXR Vibrations (Off)"
    if ( IsControllerModeActive() )
        label = "%[X_BUTTON|]% " + label
    SetFooterText( GetMenu( "TF2VRSettings" ), int( Hud_GetScriptID( data.vguiElem ) ), label )
}

void function TG_ToggleVibrations( var button )
{
    if ( !TG_SettingsVisible() )
        return
    bool enabled = GetConVarBool( "tf2vr_truegear_openxr" )
    SetConVarBool( "tf2vr_truegear_openxr", !enabled )
    // CircuitLord saves profile settings when this menu closes.
    UpdateFooterOptions()
}
