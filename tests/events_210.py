"""Run the actual campaign callbacks against synthetic hands and shield contacts."""
from pathlib import Path
import tempfile,re,subprocess,sys
root=Path(__file__).resolve().parent.parent
mod=root/'mod'
if not (mod/'mod.json').exists():mod=root/'TF2VR/mods/TrueGear.Events'
vs=mod/'mod/scripts/vscripts'
src=(vs/'tg_events_hands.gnut').read_text()+'\n'+(vs/'tg_events_titan_shields.nut').read_text()
signals=(vs/'tf2vr_signals.nut').read_text()
src+='\n'+signals[signals.index('string function TG_ClassifyDamage'):signals.index('// Each monitor owns')]
campaign=(vs/'tf2vr_campaign.nut').read_text()
src+='\n'+campaign[campaign.index('void function TG_DrawAck'):campaign.index('// Single-player only.')]
def state(m):
    fields=[]
    for line in m[1].strip().splitlines():
        _,key,_,value=line.strip().split()
        fields.append(key+'='+value)
    return '::tgHands <- {'+', '.join(fields)+'}'
src=re.sub(r'struct\s*\{([^{}]+)\}\s*tgHands',state,src)
src=re.sub(r'struct TGParticleWallState.*?\} file','::file <- {walls=[]}',src,flags=re.S)
src=src.replace('TGParticleWallState state','local state={owner=null,wall=null}')
src=re.sub(r'^(?:untyped|global function .*)$','',src,flags=re.M)
types=r'\b(?:int|bool|float|entity|vector|string|void|array<string>) '
src=re.sub(types+r'function ','function ',src)
src=re.sub(types+r'(\w+) =',r'local \1 =',src)
src=re.sub(types,'',src)
scenario=r'''
::TEAM_INVALID <- -1
::TEAM_UNASSIGNED <- 0
::TEAM_SPECTATOR <- 1
::TEAM_BOTH <- 4
::GUN_SHIELD_WALL <- "gun_shield_wall"
::DF_NO_INDICATOR <- 8192
::DF_SHIELD_DAMAGE <- 2
::DF_EXPLOSION <- 4
::DF_MELEE <- 8
::DF_BULLET <- 16
::DF_IMPACT <- 32
::DF_SHOTGUN <- 64
::eDamageSourceId <- {fall=3}
::now <- 0.0
::keys <- {}
::output <- []
::cv <- {tf2vr_gun_slot=0,tf2vr_gun_ack=0,tf2vr_tg_draw_ticket=0,tf2vr_tg_pickup_ticket=0,tf2vr_reload_empty_grabs=0,tf2vr_reload_magazine_out=0}
::gun <- {empty=true,ammo=0,GetWeaponPrimaryClipCount=function(){return ammo}}
::actor <- {titan=false,GetActiveWeapon=function(){return gun},EyePosition=function(){return {z=60.0}},
    IsTitan=function(){return titan},IsPlayer=function(){return true},GetTeam=function(){return 2},ContextAction_IsActive=function(){return false}}
::enemy <- {GetTeam=function(){return 3}}
::ally <- {GetTeam=function(){return 2}}
function Time(){return now}
function GetConVarInt(k){return cv[k]}
function SetConVarInt(k,v){cv[k]=v}
function GetLocalClientPlayer(){return actor}
function GetLocalViewPlayer(){return actor}
function GetPlayerArray(){return [actor]}
function TG_Local(){return actor}
function TG_Log(s){}
function TG_Direction(p,v){return 0}
function IsMultiplayer(){return true}
function TF2VR_EmptyHands(w){return w.empty}
function TF2VR_WeaponHand(){return 1}
function IsAlive(p){return true}
function IsValid(p){return p!=null}
function IsEnemyTeam(a,b){return a!=b}
function TG_Play(k,x,y,z){output.append(k);keys[k]<-true}
function DistanceSqr(a,b){return (a.x-b.x)*(a.x-b.x)+(a.z-b.z)*(a.z-b.z)}
function pt(x,z){return {x=x,y=0.0,z=z}}
function frame(hand,off){now+=0.02;TrueGear_ObserveHandPoses(off,hand,pt(-8,30),pt(8,30))}
function one(key){assert(output.len()==1 && output[0]==key);output.clear()}
function none(){assert(output.len()==0)}
local low=pt(0,20)
frame(low,low)
TG_DrawAck(actor,["3","0"])
frame(low,low)
none()
foreach(item in [[0,-8,"left_shoulder"],[0,8,"right_shoulder"],[0,0,"shoulders"],[1,-8,"left_hip"],[3,8,"right_hip"]]){
    local hand=pt(item[1],item[0]==0?55:30)
    gun.empty=false;cv.tf2vr_gun_slot=item[0];cv.tf2vr_gun_ack++
    TG_DrawAck(actor,[cv.tf2vr_gun_ack.tostring(),item[0].tostring()])
    frame(hand,low);one("vr_slot_item_taken_"+item[2])
    frame(hand,low);none()
    gun.empty=true;frame(hand,low);one("vr_slot_item_stored_"+item[2])
    frame(hand,low);none()
}
gun.empty=false;cv.tf2vr_gun_ack++
TG_WorldAck(actor,[cv.tf2vr_gun_ack.tostring(),"1","0","0","0","0","0","0","0"])
frame(low,low);one("vr_item_grabbed_right")
frame(low,low);none()
foreach(item in [[-8,"left_shoulder"],[8,"right_shoulder"],[0,"shoulders"]]){
    cv.tf2vr_reload_magazine_out=1
    frame(low,pt(item[0],55));none()
    cv.tf2vr_reload_magazine_out=0;gun.ammo++
    frame(low,low);one("vr_ammo_pouch_taken_"+item[1])
}
cv.tf2vr_reload_magazine_out=1;frame(low,pt(-8,55));cv.tf2vr_reload_empty_grabs++
frame(low,low);gun.ammo++;frame(low,low);none()
TrueGear_ObserveItemGrip(actor,0,1,true);one("vr_item_grabbed_left")
TrueGear_ObserveItemGrip(actor,1,1,false);none()
TG_Damage(5,low,8192,0,null);one("combat_damage_taken_nondirectional")
actor.titan=true
local w={kind="",GetWeaponOwner=function(){return actor},GetWeaponClassName=function(){return kind},GetWeaponUtilityEntity=function(){return sphere}}
::sphere <- {GetClassName=function(){return "vortex_sphere"},GetTargetName=function(){return GUN_SHIELD_WALL},GetOwner=function(){return actor},GetParent=function(){return w},GetOwnerWeapon=function(){return w}}
foreach(k in ["vortex","sword","heat","gun","particle"]){
    w.kind=TrueGear_TitanShieldWeaponClass(k)
    TrueGear_OnTitanShieldImpact(actor,k,w,ally,low);none()
    if(k=="particle") TrueGear_OnTitanParticleWallCreated(actor,sphere)
    if(k=="particle"||k=="gun")TrueGear_OnTitanParticleWallImpact(sphere,"projectile",enemy,low)
    else TrueGear_OnTitanShieldImpact(actor,k,w,enemy,low)
    one(TrueGear_TitanShieldImpactName(k))
}
w.kind="mp_titanweapon_vortex_shield"
TrueGear_OnTitanVortexReflected(w,0,0);none()
TrueGear_OnTitanVortexReflected(w,1,0);one("titan_vortex_shield_reflect")
assert(keys.len()==22)
print("22 additional events and rejection cases OK\n")
'''
with tempfile.TemporaryDirectory() as d:
    path=Path(d)/'simulation.nut'
    path.write_text(src+'\n'+scenario,encoding='utf-8')
    result=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=10)
    if '22 additional events' not in result.stdout or result.returncode:
        print(result.stdout[-750:],result.stderr[-750:])
        for line in re.findall(r'line [=( ]*(\d+)',result.stderr,re.I)[:3]:
            print(line,path.read_text(encoding="utf-8").splitlines()[int(line)-1])
        raise SystemExit(1)
    print(result.stdout.strip())
