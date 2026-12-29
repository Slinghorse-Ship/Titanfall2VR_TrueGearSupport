// Exercise the real footer callbacks using mock controls and game frames.
::BUTTON_X <- 3
::uiGlobal <- {menus={}}
::active <- null
::pad <- false
::registrations <- 0
::label <- ""
::press <- null
::visible <- null
::render <- null
::id <- "tf2vr_truegear_openxr"
vars[id] <- 1
function GetMenu(name) {return uiGlobal.menus[name]}
function GetActiveMenu() {return active}
function IsControllerModeActive() {return pad}
function GetConVarBool(k) {return GetConVarInt(k)!=0}
function SetConVarBool(k,v) {assert(k==id);vars[k]=v?1:0}
function Hud_GetScriptID(elem) {return elem}
function SetFooterText(menu,index,text) {
    assert(menu==active && index==4)
    label=text
}
function AddMenuFooterOption(menu,button,padText,text,select,show,draw) {
    assert(menu==GetMenu("TF2VRSettings") && button==BUTTON_X && text=="OpenXR Vibrations")
    registrations++
    press=select
    visible=show
    render=draw
}
function UpdateFooterOptions() {if (visible()) render({vguiElem=4})}
TG_AddVibrationOption()
assert(registrations==0)
uiGlobal.menus.TF2VRSettings <- {}
TG_AddVibrationOption()
TG_AddVibrationOption()
assert(registrations==1 && !visible())
press(null)
assert(GetConVarBool(id))
active=GetMenu("TF2VRSettings")
UpdateFooterOptions()
assert(label=="OpenXR Vibrations (On)")
press(null)
assert(label=="OpenXR Vibrations (Off)")
pad=true
steps=[
    function(){pilot.gun=Gun("mp_weapon_r97")},
    function(){pilot.gun.ammo--},
    function(){press(null);assert(label.find("(On)")!=null)},
    function(){},
    function(){press(null);assert(label.find("(Off)")!=null)}
]
TG_Monitor()
assert(xrStates.len()==3 && xrStates[0]=="off" && xrStates[1]=="on" && xrStates[2]=="off")
assert(history.len()>0)
TG_Monitor()
assert(xrStates.len()==4 && xrStates.top()=="off")
print("verified menu\n")
