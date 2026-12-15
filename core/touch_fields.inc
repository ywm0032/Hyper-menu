// Part of the tool schema. Keep the original size, alpha and color keys.
inline const string touchShapes="Circle|Ring|Rounded square|Square|Triangle|Diamond|Hexagon|Star|Crosshair|Custom image|Custom shape";
inline const string touchEffects="None|Ripple|Pulse|Expand|Shrink|Fade|Bounce";
inline const string timerModes="Milliseconds|Seconds|Circular|Bar";
inline const string timerSides="Above|Below|Left|Right|Centre";
inline const std::array<const char*,7> touchSections={"General","Appearance","Shapes & images","Timer","Trails","Animations","Input Information"};
inline const std::array<Fields,7> touchTabs={{
    {
        {"shape","Shape","Circle",touchShapes},{"size","Touch radius",8,2,40,.5},{"alpha","Opacity",.8,.05,1,.05},
        flagField("separate","Colour by input"),flagField("keys","Keyboard (PC)",true),flagField("pointers","Touch & mouse",true)
    },{
        tintField("color","Fill colour","#BA78FF"),tintField("outline","Outline","#F4E9FF"),
        {"stroke","Outline width",1,0,6,.25},{"glow","Glow",.15,0,1,.05},flagField("shadow","Shadow",true),
        flagField("stateColours","State colours",true),tintField("pressed","Pressed","#F4E9FF"),
        tintField("holding","Holding","#AB65FF"),tintField("released","Released","#71DEFF")
    },{
        {"imageScale","Image scale",1,.25,4,.05},{"imageAngle","Rotation",0,-180,180,5},
        flagField("tint","Tint image"),tintField("imageColour","Image colour","#BD90FF"),
        {"outlineShape","Draw shape",string(input::TouchOutline::initial),"touch-outline"}
    },{
        flagField("timer","Hold timer"),{"timerStyle","Format","Milliseconds",timerModes},
        {"font","Font","Roboto Mono","Inter|Inter Bold|Roboto Mono|GD Big|GD Chat|GD Gold|Inter Light|Inter Black|Roboto Mono Bold|GD 01|GD 05|GD 12"},
        {"fontSize","Timer size",9,5,24,.5},tintField("timerColour","Timer colour","#FFFFFF"),
        {"side","Position","Above",timerSides},{"interval","Full scale (s)",1,.1,30,.1}
    },{
        flagField("trail","Touch trails"),tintField("trailColour","Trail colour","#B681FF"),
        {"trailWidth","Thickness",3,.5,15,.25},{"length","Length (points)",110,5,800,5},
        {"life","Lifetime (s)",.45,.05,5,.05},{"trailAlpha","Trail opacity",.75,.05,1,.05},
        {"smooth","Smoothing",.5,0,1,.05},{"fadeTime","Fade (s)",.25,0,3,.05},
        flagField("rainbow","Rainbow"),{"trailGlow","Trail glow",.15,0,1,.05},
        flagField("taper","Tapered",true),flagField("dots","Dotted")
    },{
        {"pressFx","On press","Ripple",touchEffects},{"holdFx","While holding","Pulse",touchEffects},
        {"releaseFx","On release","Fade",touchEffects},{"rate","Speed",1,.25,4,.05},
        {"amount","Intensity",.7,0,1,.05}
    },{
        flagField("coords","Coordinates"),flagField("id","Touch ID"),
        flagField("duration","Hold duration"),flagField("total","Total presses"),
        flagField("gap","Time since tap"),flagField("velocity","Speed"),
        flagField("state","Input state"),flagField("simultaneous","Active inputs")
    }
}};
// Both editors use the same colour, trail and timer keys. Switching views
// does not overwrite the user's custom images, outlines or effects.
inline const Field ringWidthField{"ringWidth","Ring width",2,1,4,.25};
inline const Fields simpleTouchFields={
    tintField("color","Circle colour","#BA78FF"),flagField("trail","Show trail"),flagField("timer","Hold timer"),ringWidthField
};
inline Fields allTouchFields(){
    Fields out{flagField("advancedTouch","Advanced style"),ringWidthField};
    for(auto const& tab:touchTabs)out.insert(out.end(),tab.begin(),tab.end());
    return out;
}
