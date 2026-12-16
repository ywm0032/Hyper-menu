#pragma once
#include "lab.hpp"
#include <set>

namespace hypermenu::manual {
using hx::string;
using hx::View;
inline const auto chapters=hx::split("Start here|Labels|HyperFormat|HUDs & images|Events & motion|Project Code|Studio files|Recipes|Editor Tools|Practice|Performance|Settings|Troubleshooting|Variables|Tool reference");
inline constexpr int formatSample=hx::Kinds,quickSample=formatSample+1,expressionSample=quickSample+1;
struct Article {
    string chapter,title,body,code;
    int sample=-1,tool=-1;
    string key()const{return chapter+"/"+title;}
    string destination()const{
        if(code.empty())return "";
        if(sample==formatSample)return "Label content";
        if(sample==expressionSample)return "Expression";
        if(sample==quickSample)return "Studio file";
        return "Project Code  /  "+hx::pages.at(sample);
    }
};
inline std::vector<Article> makeBook(){
    std::vector<Article> book;
    string section;
    auto add=[&](string title,string body,string code="",int sample=formatSample){
        book.push_back({section,std::move(title),std::move(body),std::move(code),sample});
    };
    section="Start here";
    add("Read the dot","Green means no restricted Hyper Menu tool has affected this attempt. Red stays until the next clean attempt. Safe Mode can also be on for an allowed tool. The dot cannot check other mods or leaderboard rules.");
    add("Save a setup","Open Utilities and tap More tools. Save a profile, then choose a level, mode or practice filter to load it automatically. Clear the rule to go back to your normal settings.");
    add("Music files","Open Practice Music Bypass, Menu Music Changer or Death Sound Customiser. Tap Import audio to copy an MP3, OGG or WAV. Use Audio Mixer for speed, volume, offset and playback during pause.");
    add("Practise a hard section","Open Smart Practice and tap Report. Choose Use section to copy the recommended range into Section Practice. Enable it in practice to repeat the section.");
    add("Read this guide","Pick a chapter in Contents or search for a word like trail. The list on the left shows matching articles. Tap one to read it. Swipe the article to turn a page. The bookmark icon saves the current page on this device.");
    add("Three ways to build","For a number on screen, start in Formatting and add a label. For an interface, create a HUD and connect components. To edit the same project in text, open Project Code on an item. The quick Studio files have a smaller command set and a separate preview.");
    add("The sidebar","Tap H to open the menu. The lightning bolt opens Cheats. The ruler opens Editor Tools. The T opens Formatting and the code brackets open Studio. Return to the book for your last article. The gear opens Settings.");
    add("Tap, hold and star","Tap a switch to enable a tool. Hold its name to open the settings. The star saves the tool to Favourites without changing its state. In Cheats, tap the star at the top to see only favourites. Tap it again to return to categories.");
    add("Find a control","Use the magnifying glass in Cheats. Type a name or one of its settings, then tap Find. Try searching for a colour or a shortcut. A tool can be enabled but waiting for practice, the right gamemode or a second player.");
    add("Try a small project","Start on a local practice level. Add a progress label, put it at Top centre and make it visible in Practice. Pause and change its font. Once you like the position, add a bar. Export a copy before trying a new arrangement.","Run {attempt}    {progress:0.0}%");
    add("Save your work","Formatting saves edits locally. Undo and redo keep up to 20 project snapshots in memory. Export a workspace before replacing it or moving devices. Keep the PNG files with your backup. A project can refer to an image without containing the pixels.");

    section="Labels";
    add("Your first custom label","Open Formatting, choose Labels and press +. Select Custom label, give it a name and paste the example into the content field. Check the live result and tap Apply. Name identifies the item in the list. Content is what you see during play.","{player.name}   /   {level.name}");
    add("Start from a counter","Choose a starter such as FPS or Current Progress. Change Content in General to combine counters. Duplicate the label before experimenting so you can compare both versions. Move one copy lower to keep the numbers readable.","{fps:0} FPS    {cps:0} CPS");
    add("Anchor a label","Open Transform. The nine anchor buttons use the edges and centre of your screen. Pick Centre to reset both offsets, then adjust X and Y. Positive X moves right. Positive Y moves down. Check the result after changing scale or rotation.");
    add("Precise placement","Drag the label in the preview. Release near a centre line to snap to it. Use the resize handle to change its box. If the text shrinks, give it more width. Anchor places the box and text alignment places letters inside it.");
    add("Font and spacing","In Appearance each font button shows its own face. Try Roboto Mono for changing numbers or GD Big for a short title. Wide letters need more room. Reduce letter spacing before reducing type size. Some international characters use your system font.");
    add("Plain text or a panel","New text starts with a transparent background. Increase BG opacity, choose a dark background and adjust the radius for a card. Padding leaves room inside it. To get plain text again, set BG opacity to zero and remove any panel tag.");
    add("Visibility rules","General can restrict an item to practice, normal play, the editor or pause. Gamemode adds another requirement. Try the expression below in Condition. All active restrictions need to pass together. Clear the condition to show it in other modes.","practice && gamemode == \"Wave\"",expressionSample);
    add("Refresh interval","Fast values like speed benefit from a shorter refresh. A name or level title rarely changes, so a larger interval saves work. Refresh is measured in milliseconds. A value of 250 requests about four label updates each second.");
    add("Link a new event","Select a label, open General and tap Event. Pick New event to edit a connected event immediately. Change its trigger and action, then go back to the label. Edit linked returns to that event. Choosing None removes the connection.");

    section="HyperFormat";
    add("Braces and plain text","Characters outside braces print as written. Inside braces use a variable or a calculation. Keep the spelling and capital letters from the Variables chapter. Add the percent sign after the closing brace so it appears once.","Attempt {attempt}   Best {bestRun:0.0}%");
    add("Precision and rounding","Put a colon and a pattern after a number. Use 0 for a whole number, 0.0 for tenths and 0.00 for hundredths. This changes the displayed value. The underlying number is still available to other calculations.","{fps:0} FPS    {frameTime:0.00} ms");
    add("Clocks and timers","Run time begins with the attempt. Session time covers the playing session. Use mm:ss for short runs and hh:mm:ss when the hour matters. Both patterns expect seconds. Do not feed them frameTime, which is in milliseconds.","{runTime:mm:ss}   {sessionTime:hh:mm:ss}");
    add("Safe division","Put arithmetic inside one pair of braces. At the start of an attempt runTime can be zero. Use max to keep the divisor at least one. The first second shows the accumulated clicks. After that the result is a rate.","{round(clicks / max(runTime, 1), 2)} CPS");
    add("Clamp a value","Use min for an upper bound, max for a lower bound and clamp for both. The expression below calculates the remaining percentage and keeps it between 0 and 100. Replace progress with another percentage to reuse it.","{clamp(100 - progress, 0, 100):0.0}% left");
    add("Floor, ceil and abs","Floor rounds toward negative infinity. Ceil rounds toward positive infinity. Use abs to remove the sign when direction does not matter. For a speed readout, the next example displays the magnitude of the player's vertical velocity.","{abs(player.velocity):0.00}");
    add("Distances and powers","pow(x, 2) squares a value. The square root of two squared offsets added together gives the distance between points. This example measures from the level origin using player coordinates. It does not measure remaining progress.","{sqrt(pow(player.x,2)+pow(player.y,2)):0}");
    add("Waves and curves","sin and cos take angles in radians. Multiplying time by about 6.283 gives one cycle per second. The expression below ranges from zero to one. If you try log, give it a positive number to keep the result defined.","{(sin(runTime * 6.283) + 1) / 2:0.00}");
    add("Autocomplete a counter","Type a brace and the first few letters of a variable in a label. Try cps. to narrow the list. Tap a suggestion to replace the partial token. In a condition or a custom variable, begin typing the name directly. Variables you create also appear.","{cps} CPS    Peak {cps.peak}    Avg {cps.average:0.0}");
    add("Show a different value","The if function picks a value using a condition. Quote text in each branch. It also works in your Variable expressions. In Variables, add a new item called fast and set its value to cps >= 6. Use {fast} in another label.","{if(input.held, 'Held', 'Ready')}");
    add("React to a hold","Use a colour expression to turn text green while an input is held. Replace the test with cps >= 6 to respond to a click rate. Use input.p2 to watch a second player.","<color={if(input.held,'#51E69C','#B987FF')}>{input.state}</color>");
    add("Track frame pacing","Measure frame time in milliseconds. A lower number means less time passed between rendered frames. This example highlights intervals above 16.7 ms.","<if frameTime > 16.7><color=#FF8750>Slow</color><else>OK</if> {frameTime:0.00} ms");
    add("Choose between messages","Put a test after if. The first part appears when it passes. The optional else part handles other values. Always close the if tag. You can place a variable inside either message and keep the other one plain.","<if fps >= 60>Smooth<else>Below 60</if>");
    add("Compare text and numbers","Use == for equality and != for inequality. Compare numbers with <, <=, > or >=. Put text such as a gamemode name in quotes. In a Condition field write the expression directly, without the label braces.","gamemode == \"Ship\" && progress >= 20",expressionSample);
    add("Combine conditions","Both sides of && must pass. Either side of || can pass. A leading ! reverses a test. Use parentheses to group alternatives. The example shows a HUD in normal play when either Ship or Wave is active.","!practice && (gamemode == \"Ship\" || gamemode == \"Wave\")",expressionSample);
    add("Emphasis","Use matching pairs of b, i, u and s tags for bold, italic, underline and strikethrough. Close the most recently opened style first. If you want a counter to stay regular, put it after the closing tag.","<b>Attempt</b> <i>{attempt}</i>");
    add("Text colours","Use a six-digit RGB colour after color. Each pair of digits controls red, green or blue. Close the tag where the original colour should resume. The colour picker in Appearance is a convenient way to check the shade.","<color=#A855F7>{player.name}</color>");
    add("Font, size and opacity","Use the font name shown in Appearance. A size tag affects the characters inside it. Opacity ranges from 0 to 1. Keep the main number fully visible and soften its unit if the two compete for attention.","<font=Roboto Mono>{fps:0}</font> <opacity=0.6>FPS</opacity>");
    add("Edges on busy levels","An outline can keep a small counter visible when the background changes. Start at thickness 1. A shadow adds a second offset drawing. For a HUD full of changing labels, reserve outlines for the most important values.","<outline color=#000000 thickness=1>{fps:0}</outline>");
    add("Custom variables","Create a variable in Formatting, name it remaining and paste the expression below into Expression. Then add {remaining:0.0}% to a label. Use one definition for several displays. Keep names distinct from built-in variables.","max(0, 100 - progress)",expressionSample);
    add("Read a formula error","Start with one working variable. Add the operator and second value. Check each closing bracket before adding a style. A missing brace, an unknown variable or division by zero can stop a formula. Compare your input with this working baseline.","{round(progress, 2)}%");


    section="HUDs & images";
    add("Build a HUD","Create a HUD named Training. Add a label and a progress bar. Select each item, open Connections and choose Training under HUD. Turn Training off to check both disappear together. If one stays visible, inspect its HUD field.");
    add("Stack layers","Give the panel a lower Layer than its text and the graph. Larger layers draw in front. Select a background, place it and turn on Lock position so you can drag the smaller items over it. Avoid stacking a full-size button over other controls.");
    add("Group components","Create a Container, then set Group under on each child. Child offsets are relative to the parent. Move the parent to relocate the group. Use a Row or Column to let the layout handle spacing for you. A group can be nested eight levels deep.");
    add("Rows, grids and scrolling","Use a Row for a horizontal set of counters. A Column stacks labels down the screen. A Grid starts a new row after the chosen number of columns. Set Item spacing for the gaps. A Scroll view clips its children to the visible area.");
    add("Make a progress bar","In Components choose Progress bar. Enter progress as Data source, Minimum 0 and Maximum 100. Give the bar a width of 180, a height of 8 and a radius of 4. Enable Smooth fill and place it underneath the percentage label.");
    add("Plot a live graph","Set a Graph component to frameTime. Choose a range of 0 to 35 and a history of 10 seconds. Slow frames appear as tall peaks. Try Area to make clusters stand out or Heatmap to compare samples by colour. History keeps up to 300 samples.");
    add("Interactive HUD controls","Give a button a short caption and link it to an event. A toggle or slider can write to a linked variable. Use that variable in a label to watch the value change. Keep controls away from your jump area and test both players.");
    add("Import a PNG","Create an item in Images and choose a local PNG up to 2 MB and 1024 pixels per side. Lock the aspect ratio before resizing. Crop removes equal margins on opposite edges. Set the tint to white to keep the original colours.");
    add("Reuse an image","Make a component of type Image. Under Connections choose its source image. The same artwork can appear in several HUDs with distinct positions. Use a small PNG to keep loading quick, and keep a copy if you export your project.");
    add("Switch presets","Create a preset and choose its HUD. Turn on Automatic and set the condition below to select it in practice. The first matching automatic preset wins. Make rules mutually exclusive or put the most specific one first.","practice == 1",expressionSample);

    section="Events & motion";
    add("Start with an event","An event listens for a trigger, checks a condition and runs an action. Make an event with onAttempt, choose Notify and enter the example as Value. Restart a practice attempt to see the number change. Notifications disappear when tapped.","Attempt {attempt}");
    add("Connect several labels","Add an event to two labels in Connections. Leave the event Target empty so linked items can respond together. Choose a specific Target to affect just one. Use Colour with a hex value to check the link before adding an animation.");
    add("Cross a percentage","Choose onProgressReached and set Progress % to 75. Use Notify for your message. Crossing the threshold fires the event. A check such as progress >= 75 belongs in Condition when you want another trigger to work only late in a run.","Final quarter    {runTime:mm:ss}");
    add("Clicks and releases","onClick fires on a press. onRelease fires when the input ends. Use separate events and different colours to make a visual key indicator. Add a short cooldown to a sound if repeated clicks are noisy. Try it with only one input first.");
    add("Chain three actions","Set the main action in General. Open Connections for Action 2 and Action 3. For a new best, choose onNewBest, then change a label's colour, play an animation and send a notice. Give each action the intended target or variable.");
    add("Delay, cooldown and limit","Delay waits before an action runs. Cooldown controls how soon another trigger can be accepted. Both fields use milliseconds. Set Limit to 1 for a single activation or 0 for no limit. Test rapid clicks to see the difference.");
    add("Animate a retry","In Animations choose popup and set Duration to 250 ms. Link it to a label. Create an onAttempt event with Play and pick that animation. Connect the event to the label. Use the timeline to preview the motion before a run.");
    add("Shape the motion","Linear keeps a steady pace. In starts slowly, Out settles slowly and Smooth eases both ends. Enable Mid keyframe. Set Key time to 0.35 and Key value to 0.8 to cover most of the change during the first third of playback.");
    add("Repeat and reverse","Use Repeat for a fixed number of plays and Loop for continuous movement. Reverse changes the direction. Pair a repeating pulse with a Stop action when the cue is over. Check that the text still conveys the message with Reduced Motion enabled.");
    add("Choose an action","Show and Hide change visibility. Text can include variables. Colour takes a hex value. Opacity adjusts transparency. Sound uses click or notify. Set variable replaces its value and Add variable increments it. Switch HUD changes the displayed interface.");

    section="Project Code";
    add("Open the right editor","Select an item in Formatting and tap the code icon. Project Code edits that item. Keep the first line with its type and ID when editing properties. Alternatively paste one complete matching tag. The example replaces a label's text.","<text>Run {attempt}   {progress:0.0}%</text>",hx::Label);
    add("Read an item record","An item starts with a header such as @label 4. The number belongs to that project. Each following line holds a property name, a space and its value. Edit text under the existing header. Keep IDs stable so events still point to the correct item.");
    add("Edit with tags","Start with a label. Replace its editor contents with the example. The tag keeps the selected identity. Validate checks it, Format converts it into property lines and Apply saves it. Open Appearance to inspect the resulting colour and size.","<label size=14 color=#A855F7>\n  {level.name}\n</label>",hx::Label);
    add("Style a number","Use a text tag outside and HyperFormat inside. The tag controls the item, while the inner styles affect pieces of the message. Try this example in a label. Keep the closing text tag even when the message is just one number.","<text align=Centre>\n  <b>{fps:0}</b> FPS\n</text>",hx::Label);
    add("A progress component","Create a Component and open its code. Use braces around the source name. The bar fills from zero to 100 as your percentage changes. The word smooth enables smooth fill. Check the preview before resizing it in Transform.","<progressbar value={progress} max=100\n width=190 height=10 radius=5\n color=#A855F7 animation=smooth />",hx::Component);
    add("A frame graph","Use a single graph tag on a Component. The example plots the last ten seconds of frame times. Try bar, area, circular or heatmap for type. Change the maximum if the peaks run into the top of the plot.","<graph type=line value={frameTime}\n history=10s min=0 max=35\n width=170 height=46 smooth=true />",hx::Component);
    add("Layout in code","A container tag creates the parent only. Open the child records in Design and connect them with Group under. The grid below uses two columns. Adjust the width of each child to leave space for padding and the gap.","<grid columns=2 gap=5 padding=5\n width=200 height=70 />",hx::Component);
    add("Build a button","A button can display live values. Paste this into a Component, then use Connections to give it an event. The caption alone does not define an action. Check that another control does not cover its tap area.","<button width=110 height=24\n background=#6D28D9>Run {attempt}</button>",hx::Component);
    add("Create an animation","Open an Animation record. Set its effect and timing with this tag. A duration can be written as 300ms or 0.3s. Use Format to see the stored milliseconds. Link it to your label and start it from a Play event.","<animation type=popup duration=300ms\n delay=80ms ease=Out />",hx::Animation);
    add("Write an event","Open an Event record. This example sends a short notice after a new attempt. Attribute values containing spaces need quotes. The braces in the quoted argument stay intact for the formatter. Try onCheckpoint after testing onAttempt.","<event trigger=onAttempt action=Notify\n argument=\"Try {attempt}\" cooldown=250ms />",hx::Event);
    add("Define a variable","Open a Variable record. Give it a unique name using letters, numbers and underscores, starting with a letter. Add this example and use {timeLeft} in a label. Change 60 to the duration of your own practice challenge.","<variable name=timeLeft>\n  max(0, 60 - runTime)\n</variable>",hx::Variable);
    add("Find and repair a draft","Search for the old value. Check every occurrence before Replace all because it also changes matching words inside text. Undo reverses a draft edit. Validate before Apply. Cancel discards the draft and leaves the saved record unchanged.");
    add("Know the limits","Project Code accepts one item per tab. A workspace holds up to 96 records and 96 KiB. The overlay considers up to 40 drawable records. HyperScript uses built-in expressions and actions. It cannot load native code or make network requests.");

    section="Studio files";
    add("Write a quick HUD","In Hyper Studio open Code and create a file. Paste this complete program. Each command occupies one line. Use Build HUD to check the file, then Run to preview it. The mobile layout puts the file list next to the editor.","panel on\ncolor #A855F7\nsize 12\nlabel Tries {attempts}",quickSample);
    add("Connect three counters","Quick HUD files recognise attempts, resets and completions. The first and last come from game counters. Resets tracks observed retries. The example updates when you restart. Adjust its colour or size in Design.","label Attempts {attempts}\nlabel Retries {resets}\nlabel Clears {completions}\non reset",quickSample);
    add("Use a goal bar","bar needs a statistic and a positive goal. The example fills a bar toward 100 observed resets. Set bar off to remove it. A file must contain a label or an active bar. Choose a goal larger than your current count.","panel off\nlabel Retries {resets}\nbar resets 100\non reset",quickSample);
    add("Design and Logic","Design changes the panel, size and colour of the active quick file. Logic controls refresh. on manual keeps the initial values between attempts and on reset refreshes them. Return to Code to see the changed command.","size 14\nlabel Attempts {attempts}\non manual",quickSample);
    add("Files and recovery","Open a file from the explorer. Closing its tab keeps the file. Drafts save locally while you type. Use the undo and redo controls for up to 24 edits per file while the menu is open. Confirm deletion only after saving a copy you care about.");
    add("Check a failed build","Read the line number in the console or the mobile status area. Check for an unknown command, an invalid hex colour or a missing brace. Use size 8 to 22 and at most four short ASCII labels. A quick file holds 64 lines and 2,048 bytes.");
    add("Preview and apply","Run displays the current file. Apply HUD saves a separate snapshot for play. Further edits affect the draft until you apply again. Disable returns to the built-in HUD settings. Use the HUD project command to return to your connected Formatting items.");


    section="Recipes";
    add("Build a practice strip","Create a HUD called Practice strip. Add a label with the example. Choose Top centre and set Visible in to Practice. Add a progress bar underneath and connect both to the same HUD. Turn practice on and watch the two appear together.","{progress:0.0}%   /   {runTime:mm:ss}");
    add("Highlight a slow frame","Start with a frame time label. Set the refresh interval to 100 ms. This condition prints a warning above 17 ms, slightly longer than the budget for a 60 FPS frame. For 120 FPS try 8.4 instead.","<if frameTime > 17>Slow <else>OK </if>{frameTime:0.0} ms");
    add("Track a personal best","Use two values in one label. Previous Run is the last recorded attempt. Best Run includes your highest observed progress. To measure how far you still need to go, subtract progress from bestRun and clamp the result to zero.","Best {bestRun:0.0}%    Gap {max(0,bestRun-progress):0.0}%");
    add("Show contact statistics","Create a label and set Noclip only in General. Use the contact count and accuracy side by side. A continuous contact can last several frames. Accuracy describes time without contact, so two runs with equal counts can have different values.","{noclip.deaths} hits   {noclip.accuracy:0.00}%");
    add("Count checkpoints","Create a variable named checkpointsSeen with Expression 0. Make an onCheckpoint event. Choose Add variable, select checkpointsSeen and set Value to 1. Show {checkpointsSeen} in a label. Add an onAttempt event with Set variable and Value 0 to reset it.");
    add("A changing mode label","Add one label for the current gamemode and place it near the top. Use an onGamemodeChange event with Play and a short pulse animation. Leave Loop off. The label stays readable between changes even if you turn Reduced Motion on.","{gamemode}    {speed:0.00}x");
    add("Check a layout in dual","Put separate labels at Top left and Top right, then create a centred mode notice with this example. Make the side labels narrower if they overlap. Check the shortest screen you use before saving the layout.","<if player.dual>Dual<else>Solo</if>");

    section="Editor Tools";
    add("Start in a local level","From Create, edit a local level and open H. Choose the ruler on the sidebar. Select objects in the GD editor before opening a layout tool. The header shows your selection count. Stop playtesting before changing positions. Back up the level in Versions first.");
    add("Find and focus","In Select choose a Filter and enter its Number. Try Object ID. Tap Count, then Next or Previous to move the camera through matching objects. Select all replaces the current selection with the matches. Locked layers are excluded and large selections are capped at 2,000.");
    add("Find similar objects","Select a single object in GD. Tap Match ID to copy its object type into the filter and count that type across the level. Use Next to inspect the matches or Select all to work on them together. Clear removes the selection without deleting any objects.");
    add("Narrow a selection","First select a region in GD. Enable Selection only, choose High detail and tap Count. Select all keeps just the matching high-detail objects in that region. Inverted selection searches the whole level for unselected objects instead. Check the count before applying it.");
    add("Check overlaps","Choose Duplicates. The filter compares object ID, position to a tenth, rotation, both editor layers and colour channels. It lists later matches. Trigger settings, group assignments and scale can differ, so inspect each candidate. This tool never deletes an object.");
    add("Measure centre spacing","Select two objects. Measure reports the horizontal and vertical spans between the outermost centres, plus the midpoint. A horizontal span of 90 is three standard 30-unit steps. Focus moves the camera to the middle of the same bounds.");
    add("Align or distribute","Select at least two objects and open Align. Left, Centre X and Right line up the X positions. Bottom, Centre Y and Top do the same for Y. With at least three objects, Space X or Space Y evenly distributes the centres while keeping both endpoints.");
    add("Preview a move","Grey points mark old centres and purple points mark new centres. Cancel exits the preview without editing the level. Apply layout moves the selection together and records one GD undo step. If the selection changed, open the preview again. The arrows use GD's undo history.");
    add("Build a staircase","Select several blocks. In Patterns set X gap to 30 and Y gap to 15. Choose Stairs and inspect the rising line. Apply the result. For descending stairs, use Mirror Y in Align. Mirroring changes positions and leaves the artwork facing the same way.");
    add("Place a grid","Select twelve objects. In Patterns enter 4 columns and set both gaps to 30. Choose Grid to preview three rows centred around the selection. Extra objects occupy a partial last row. Row and Column use only the gap along that axis.");
    add("Shape an arc","Choose a radius and set Degrees to 180 for an upper semicircle. Arc includes the endpoints. Circle distributes the selection around a full turn without repeating the first position. Rotate pivots the current arrangement about its bounds. Each object's own angle stays unchanged.");
    add("Choose a grid origin","Open Grid & view. A grid size of 30 with Half-cell origin on snaps centres to 15, 45, 75 and so on. Turn it off to use multiples of 30. Use Off grid in Select to find centres outside the chosen lattice. Snap X keeps the existing height.");
    add("Nudge and zoom","Set Nudge to 1 for small corrections and choose a direction. Apply the preview to move the whole selection by that distance. Set zoom changes the camera. Set grid changes GD's editor grid. Neither command repositions objects. Use Snap XY to do that.");
    add("Follow a trigger","In Groups enter a positive group ID. Inspect group counts members and direct trigger targets. Toggle links draws up to 256 connections. Close the menu to inspect the map, then toggle again to clear. Indirect trigger chains need separate checks.");
    add("Reserve a group","Next free ID asks the editor for an available group. Copy ID puts the number on the clipboard. A suggestion is available until an object uses it. Assign the ID in GD, then use Select members or Select triggers to check the two sides of the link.");
    add("Locate dense areas","Analysis splits the level into 32 equal horizontal sections. A high column means more object centres in that section. Select Busiest section to move the camera there. Use Previous, Next and Focus to inspect neighbours. Rescan after changes. Density alone cannot predict frame rate.");
    add("Restore a version","Versions keeps five rotating slots. Back up now writes to the next slot. Auto backup checks every two minutes while the editor is active. Choose a numbered slot and Restore copy to create a separate local level. Check its contents and settings before continuing.");
    add("Preview a trail","Playtest can draw wave and ghost trails. Smooth trail softens points between adjacent samples. Clear trail discards the recorded preview. Stop the playtest to return to editing. If you hide the editor controls, use H and Show editor UI to restore them.");

    section="Practice";
    add("Full Noclip or one player","Hold Noclip in Gameplay. Enable both players for full coverage or select just one for dual sections. A Player 2 filter waits until dual play begins. The gamemode filter follows the selected player. Turn on Practice only to keep normal play unchanged.");
    add("What counts as a hit","Noclip acts when the game requests a lethal collision. You can still land, use a pad, enter a portal and activate a trigger. Sustained contact counts once per player. Two simultaneous hits in dual count twice. Accuracy measures the share of time without contact.");
    add("Flash, sound and limits","Set the flash colour, duration, opacity and fade on the Flash tab. Limits & sound adds a click for each new prevented death. A zero death or accuracy limit disables that check. With automatic restart off, passing a limit ends protection from further hits.");
    add("Cosmetic Preview Studio","Open Cheats, Cosmetics, then Preview Studio. Pick a form and use the arrows to browse frames. Adjust both colours, try a trail and tap Test death effect. Only this preview remembers the combination. The studio uses GD forms with Hyper Menu trails and bursts.");
    add("Collision Sandbox","Open Cheats, Practice, then Collision Sandbox. Drag the square onto an obstacle or press Play and time a jump. Step moves the lane forward by four physics ticks. Choose an obstacle or try Mixed. The sandbox has its own small physics model and no connection to level results.");
    add("Read a sandbox run","The counter increments once when the square enters a hazard. Clear shows the percentage of simulated time spent outside contact. A safe landing on a block keeps the run clear. Change the hit colour, flash duration and opacity. Reset clears only the current simulation.");
    add("Try Show Touches","Open Cheats, Universal, then the gear by Show Touches. Choose Circle colour, Show trail and Hold timer. Hold the preview with two fingers. Each circle has its own ring. You can try it here with the gameplay switch off.");
    add("The three-second ring","Each ring starts at the top, reaches halfway at 1.5 seconds and stays full after 3 seconds. The optional number keeps counting until you lift your finger. Moving a finger keeps its timer running. Game speed does not change the clock.");
    add("Switch touch styles","Advanced switches to your previous shapes, images and effects. Simple circle returns to the three quick controls. Colour, trail and timer choices are shared. You can keep all your custom settings while using one plain circle.");
    add("Style a pointer","General sets the shape, radius and opacity. Appearance changes the fill, border, glow and shadow. With State colours on, watch the marker change from pressed to holding to released. Turn on Colour by input to distinguish fingers by hue.");
    add("Use a touch image","Open Shapes & images and tap Import image. Choose a still PNG, JPEG or WebP up to 2 MB and 1024 pixels per side. A successful import selects Custom image. Try a transparent PNG and adjust scale, rotation and tint. A damaged file leaves your last image in place.");
    add("Draw a touch shape","In Shapes & images choose Draw shape. Drag each of the twelve dots toward or away from the centre, then choose Apply. Press in the live preview to try the outline. Save a preset to keep the shape with its colours, timer and trail.");
    add("Time a hold","In Advanced, open Timer and enable Hold timer. Milliseconds and Seconds show elapsed wall time, independent of gameplay speed. Circular and Bar fill over Full scale in seconds. Choose Centre to wrap a circular timer around your touch. Side positions make a number easier to read.");
    add("Shape a trail","Enable Touch trails. Length limits travel in screen points and Lifetime limits time. The path remembers up to 128 samples per input. Raise Smoothing to soften bends. Set it to zero for the raw path. Fade controls how long the line takes to disappear.");
    add("Style a trail","Choose thickness and opacity before adding a glow. Dotted draws evenly spaced points. Tapered narrows the far end. Rainbow changes hue along the path. For slower devices try a short solid trail with glow off.");
    add("Touch animations","Choose effects separately for pressing, holding and releasing. Try Ripple, Pulse and Fade. Speed changes animation time only. Intensity controls movement. Select None for an instant release. Reduced Motion keeps timers working and removes the marker animation.");
    add("Read input details","Input Information can show coordinates in local screen points, touch ID, hold time, total presses, gap since the previous press, movement speed, state and active input count. Each preview or attempt has its own counters. Pause and restart clear active marks.");
    add("Mouse and keyboard","On Windows, mouse clicks appear at the game pointer. Keyboard markers appear along the lower edge. Their coordinates describe the marker position. Key repeats do not count as new presses. The overlay does not save a history of keys.");
    add("Save your touch style","In Advanced, tap Slot to cycle through four presets. Save preset copies the current settings and image to that slot. Load preset restores both. Changing slots or using Defaults keeps saved presets intact. The main switch stays as you set it.");
    add("Unlock Demons","Open Cheats, Utilities and turn on Unlock Demons. Open the main level selector to play Clubstep, Theory of Everything 2 or Deadlocked. A level opened before you earn the coins uses local play through every retry. Exit to end that session.");
    add("Draw a cube","Open Cosmetics and select Icon Studio. Pick a slot, choose an ink and draw. Mirror reflects strokes. Fill paints connected cells. Drafts autosave. Wear cube applies a copy. Take off brings back your garage cube.");
    add("Share a cube","In Icon Studio, use Share and Copy code. Post just the code on your GD profile. Other Hyper Menu users can see your cube when they open the profile while that post is on its first page. Paste code imports a friend's design. Save PNG exports an image.");
    add("Normal mode physics","Physics Bypass works in normal and practice mode. Lock delta keeps steps uniform. Turn on Practice only to restrict it. A red dot marks assisted runs when Cheat Indicator is on. Restart without assists to resume normal progress.");
    add("More unlocks","In Utilities, Unlock All Icons covers the nine player forms. More unlocks adds separate switches for each form, colours, ship fires, trails and death effects. Unlock all includes the three main Demons. Reset All restores normal access.");
    add("Cosmetics in the garage","Open Cheats and choose Cosmetics. Toggle one player form, all nine forms with Unlock All Icons, or every category with Unlock Everything. Purple text means a master switch owns that choice. Turn the master off to return to your individual switches.");
    add("Return to your own icons","Pick a cosmetic in the garage. Hyper Menu leaves unlock records and currency alone. Local picks persist per account. Disable a switch to restore your earned selection. Reset All also forgets your local picks. An item earned while you were trying it remains available.");

    add("Read the two boxes","Show Hitboxes draws the player's red outer rectangle and smaller blue inner rectangle. The boxes are visual guides. At a size transition, an unavailable inner rectangle is drawn at 30% of the outer dimensions. Hold the tool to choose each colour or hide a player.");
    add("Make a dense trail","Enable Hitbox Trail. Try 120 samples, a 4 ms interval, 0.45 outline width and zero fill. Keep Auto fade and Rotate outlines off for a tight grid of red and blue rectangles. Set the inner colour to blue. The inner track is drawn after the red track.");
    add("Read a jump","A trail at 120 samples and 4 ms shows about 0.48 seconds. Thin vertical strokes show horizontal travel. On a jump, the top edges form a staircase. Intermediate boxes are interpolated visual samples. They do not report extra collision tests between updates.");
    add("Tune trail cost","Halve Samples to 60 for a shorter history. Change Interval to 8 ms to keep a similar time window with fewer boxes. Turn on Input colour dots to mark changes between press, release and contact states. Each dual player keeps a separate history.");
    add("Game or Custom","The Game renderer uses GD's debug drawing for level objects. Custom uses nearby object bounds and separate colours. Try Custom for a specific palette. Rotated rectangles are still approximations of complex hazards. Check both players when testing a dual section.");
    add("Check input timing","Enable Input Markers and choose different press and release colours. Ground Indicator distinguishes ground, air and dash. Player Guides adds centre lines. If a jump looks early, compare the first marker with the last grounded position before changing the layout.");
    add("Control practice speed","Open Speedhack. Choose a multiplier and a transition time. For a difficult section set a start and end percentage in Range. Outside the range the target returns to normal speed. Hold a preset slot to save it and tap the slot to load it.");
    add("Step through a section","Enter practice and open Frame Stepper. Use short steps to check input and contact timing. It suspends conflicting clock tools. Resume before leaving practice. Try one adjustment at a time so the effect on your route is easy to identify.");
    add("Understand Safe Mode","Check Safety for active and waiting tools. Manual Safe Mode marks attempts. Automatic Safe Mode responds to assists and chosen triggers. When an attempt shows Local only, turning off the tool does not clear that run's protection. Restart cleanly before recording an unassisted run.");
    add("Review a session","Open Analytics to compare attempts and identify repeated trouble spots. A heatmap cell covers five percent of the level. Check the input timeline and the gamemode for that area. Try the section in practice, then compare a later attempt with the earlier one.");

    section="Performance";
    add("Measure the real frame rate","The FPS counter measures rendered frames. The FPS limit is the requested interval converted into a rate. A 240 target can still produce 120 on a device limited by its display, power mode or vertical sync. Compare during play and after resuming.","{fps:0} FPS    Limit {fps.limit:0}");
    add("Read frame times","At 60 FPS each frame has about 16.67 ms. At 120 it has about 8.33 ms. A brief spike can interrupt movement even when average FPS looks good. Compare the same section twice using the same settings.","Frame {frameTime:0.00} ms    Spikes {frameSpikes}");
    add("Reduce overlay cost","Start with one counter. Add one graph, then enable trails. Compare frame times after each change. If performance drops, shorten histories and lower the refresh rate of slow counters. Avoid stacking repeated shadows, outlines and fast looping effects.");
    add("Separate clocks","FPS measures drawing. TPS counts observed updates. The simulation can perform several updates for one displayed frame. Frame Stepper changes how simulation advances during practice. Changing the FPS cap alone cannot guarantee a specific physics rate.","{fps:0} FPS    {tps:0} TPS");
    add("Compare memory use","Use the memory counter on the same level before and after importing large images. Peak tracks the highest sampled value. A single high reading is less useful than repeated growth when reopening the same scene. A zero may indicate an unavailable reading.","Memory {memoryUsage:0.0}    Peak {memoryPeak:0.0}");

    section="Settings";
    add("Move the launcher","Grab H anywhere inside its circle and drag. Settings includes an H button section for scale, opacity, visibility and movement. Turn off Snap to edge for free placement. All pages share one position. Use Reset position to return H to its starting point.");
    add("Tune motion","Use Motion to choose page travel or turn on Reduced Motion for immediate transitions. A compact menu moves by its header. Screen-edge glow is optional in fullscreen. If a slide distracts you, preview a different direction before closing Settings.");
    add("Choose colours","Tap a colour control. Drag around the wheel for hue and towards the centre for less saturation. Change brightness below it. You can enter a six-digit hex colour or three comma-separated RGB values. The ring shows your selection. Apply keeps the new value.");
    add("Profile and welcome","Your GD account name appears when available, followed by the local player name as a fallback. Select your picture in Profile. Use Replay guide to see the AI notice and eight-page tour again. The book contains the full manual and remembers your place.");
    add("Shortcuts and notices","Set the shortcut strip where it will not cover inputs. Hold mode waits for a deliberate press. Under Controls adjust Notice time and try Test notice. The line drains towards the left. Tap a notification to dismiss it before its timer finishes.");
    add("Future updates","Hyper Menu v1.00 is free. The Community Catalogue is planned for v1.50. Until then the catalogue page is a preview. Projects, presets and quick files are local. Export a copy of your workspace if you plan to move it to another installation.");

    section="Troubleshooting";
    add("A tool is waiting","Open the tool's settings and read its status. Check practice restrictions, the selected gamemode and Player 1 or Player 2. Safety lists conflicts and waiting tools. If two settings control the same feature, disable one and try again.");
    add("A label disappeared","Check Enabled, the linked HUD and the active preset. Clear the visibility condition and check the gamemode restriction. Pick Centre in Transform and set opacity to full. If the label returns, restore each setting separately to locate the cause.");
    add("The wrong text moved","A parent can control its children's positions. Check Group under and the row or grid settings. A locked item will resist dragging. Unlock it before moving it. If only the letters look offset, check text alignment and padding in Appearance.");
    add("The example failed","Check the destination printed above the example. A quick Studio file expects commands. Project Code accepts a matching item tag or one record. Label content accepts HyperFormat. A condition expects a bare expression. Remove any quotation marks added around the whole example.");
    add("The ruler shows help","Open H from inside the level editor. The main menu has no active selection or level to modify. If a playtest is running, stop it before moving objects. If a layer is locked, choose an editable selection in GD and retry.");
    add("Before importing","Export the current project. Importing a full workspace replaces it after validation. Importing a single item merges its linked records and assigns new IDs. Resolve duplicate variable names first. Keep image assets separately. Undo can restore the previous project while it is still in history.");


    section="Variables";
    static const std::map<string,string> glossary={
        {"fps","Measured rendering rate in frames per second."},{"fps.average","Average of sampled FPS readings."},
        {"fps.minimum","Lowest sampled FPS."},{"fps.maximum","Highest sampled FPS."},
        {"fps.limit","The rate requested by the current animation interval. Actual FPS can differ."},
        {"tps","Observed game updates per second."},{"frameTime","Time for a rendered frame in milliseconds."},
        {"memoryUsage","Latest process memory sample."},{"inputDelay","Milliseconds from an observed input to the next update. This excludes display latency."},
        {"cps","Presses in the recent one-second window."},{"cps.average","Presses divided by elapsed attempt seconds, using at least one second."},
        {"input.held","1 while any gameplay button is down, otherwise 0."},{"input.count","Number of gameplay controls currently held."},
        {"input.p1","1 when player one holds a gameplay control."},{"input.p2","1 when player two holds a gameplay control."},
        {"input.state","Pressed, Holding, Released or Idle. Press and release last 120 ms of game time."},
        {"cps.peak","Peak one-second click rate this attempt. Also available as cps.maximum."},
        {"cps.maximum","Highest recorded CPS for this attempt."},{"clicks","Presses observed during this attempt."},
        {"releases","Releases observed during this attempt."},{"holdTime","Duration of the longest current hold in seconds."},
        {"framePerfects","Count of very short taps around one 240 Hz step or less. This estimates tap duration only."},
        {"attempt","Current attempt number."},{"attempts.total","All-time attempts reported by GD."},
        {"attempts.session","Attempts observed in the session."},{"deaths","Recorded deaths, separate from Noclip contacts."},
        {"progress","Current level percentage. Add a percent sign after the token."},
        {"bestRun","Highest progress from the current run and the best recorded run."},
        {"previousRun","Percentage reached on the previous attempt."},
        {"gamemode","Current form, such as Cube, Ship, Wave or Swing. Quote the name in conditions."},
        {"speed","Player speed combined with the current gameplay multiplier."},
        {"gravity","Gravity direction. Upright is 1 and upside down is -1."},
        {"player.x","Player 1 horizontal position in level coordinates."},{"player.y","Player 1 vertical position in level coordinates."},
        {"player.rotation","Player 1 rotation in degrees."},{"player.velocity","Player 1 vertical velocity with its sign."},
        {"player.dual","1 while dual mode is active, otherwise 0."},{"practice","1 during practice, otherwise 0."},
        {"noclip.enabled","Whether Noclip is currently active."},{"noclip.accuracy","Percentage of attempt time without recorded contact."},
        {"noclip.deaths","Noclip contacts counted in this attempt."},{"noclip.lastDeath","Attempt time of the last Noclip contact in seconds."},
        {"noclip.tintColor","Hex string for the selected contact tint."},{"level.name","Current level title."},
        {"level.creator","Name stored as the level creator."},{"level.id","Level number. Local levels can have ID 0."},
        {"level.difficulty","GD's numeric difficulty value."},{"level.length","GD's length category value."},
        {"level.objects","Number of objects in the loaded level."},{"runTime","Elapsed seconds in the current attempt."},
        {"sessionTime","Accumulated session time in seconds."},{"totalPlaytime","Previously saved playtime plus this session, in seconds."},
        {"time","Local clock in 24-hour time."},{"date","Local date in year-month-day order."},
        {"player.name","GD account name with local player name as fallback."},{"player.stars","Star count from GD statistics."},
        {"player.moons","Moon count from GD statistics."},{"player.diamonds","Diamond count from GD statistics."},
        {"player.demons","Demon completions from GD statistics."},{"hyper.version","Current Hyper Menu display version."},
        {"hyper.activeCheats","Count of active tools in the current context."},{"hyper.safeMode","Whether Safe Mode is active for the current context."},
        {"hyper.preset","Reported preset or active HUD name."},{"hyper.accent","Current interface accent as a hex colour."},
        {"attempts","Quick HUD compatible name for total attempts."},{"resets","Local count of observed retries."},
        {"completions","Completion counter from the game."},{"noclipAccuracy","Alternative name for noclip.accuracy."},
        {"practice.completions","Tracked practice completions."},{"section.runs","Successful section runs counted by practice tools."},
        {"frameSpikes","Frames crossing the configured warning threshold."},{"memoryPeak","Highest memory use sampled in the current session."},
        {"collision.object","Object ID recorded for the latest collision."},{"collision.gap","Milliseconds between the latest input and the recorded contact. A negative value means there was no preceding input."},
        {"currentBest","Best percentage recorded for the active level."},{"cheat.name","Tool name associated with the latest toggle."}
    };
    for(auto const& key:hx::variables){
        auto def=glossary.find(key);
        string description=def==glossary.end()?"Current value in the Formatting workspace.":def->second;
        add(key,description+" Use the token below in label text. In a formula or a condition use "+key+" without the outer braces.","{"+key+"}");
    }
    section="Tool reference";
    for(int i=0;i<hx::Tools;++i){
#ifndef GEODE_IS_WINDOWS
        if(i==hx::Vsync)continue;
#endif
        auto const& spec=hx::specs[i];
        string body=spec.description;
        if(hx::practiceLocked(i))body+=" Requires practice mode.";
        else if(hx::defaultsToPractice(i))body+=" Starts with practice filtering enabled.";
        if(spec.assist)body+=" This is a gameplay assist.";
        auto options=hx::options(i);
        if(i==hx::TouchDots)body+=" Hold a circle for three seconds to fill its ring. Advanced contains images, effects and presets. Try the live preview with two fingers.";
        else if(!options.empty()){
            body+=" Settings include ";
            for(size_t k=0;k<options.size();++k){
                if(k)body+=", ";
                body+=options[k].name;
            }
            body+=".";
        }
        book.push_back({section,spec.title,body,{},-1,i});
    }
    return book;
}
inline std::vector<Article> const& articles(){
    static const auto data=makeBook();
    return data;
}
inline string lower(string value){
    for(char& c:value)c=char(std::tolower(static_cast<unsigned char>(c)));
    return value;
}
inline std::vector<string> wrap(View body,int columns){
    std::vector<string> result;
    columns=std::max(10,columns);
    while(!body.empty()){
        size_t count=body.size();
        if(count>size_t(columns)){
            auto last=body.rfind(' ',size_t(columns));
            if(last==View::npos||!last)last=body.find(' ',size_t(columns));
            if(last!=View::npos)count=last;
        }
        result.emplace_back(body.substr(0,count));
        body.remove_prefix(count);
        while(body.starts_with(' '))body.remove_prefix(1);
    }
    return result;
}
struct Reader {
    string draft,query,chapter;
    std::vector<int> rows;
    std::set<string> marks;
    int current=0,list=0;
    bool contents=false,savedOnly=false,loaded=false;
    static constexpr int perPage=6;
    Article const* article()const{
        if(current<0||current>=int(rows.size()))return nullptr;
        return &articles()[rows[current]];
    }
    void select(int row){
        current=std::clamp(row,0,std::max(0,int(rows.size())-1));list=current/perPage;contents=false;
    }
    void filter(string name,string search,bool saved=false){
        chapter=std::move(name);draft=query=hx::clean(search);savedOnly=saved;
        rows.clear();
        auto words=hx::split(lower(query),' ');
        std::vector<int> other;
        auto const& book=articles();
        for(int i=0;i<int(book.size());++i){
            auto const& a=book[i];
            if(!chapter.empty()&&a.chapter!=chapter)continue;
            if(savedOnly&&!marks.count(a.key()))continue;
            if(!query.empty()){
                string haystack=lower(a.title+" "+a.chapter+" "+a.body+" "+a.code);
                if(!std::all_of(words.begin(),words.end(),[&](auto const& word){return haystack.find(word)!=string::npos;}))continue;
                if(lower(a.title).find(lower(query))==string::npos){other.push_back(i);continue;}
            }
            rows.push_back(i);
        }
        rows.insert(rows.end(),other.begin(),other.end());select(0);
    }
    void restore(string const& location,string const& saved){
        for(auto const& mark:hx::split(saved,'\n'))if(!mark.empty())marks.insert(mark);
        loaded=true;
        filter("","");int i=0;
        for(auto const& a:articles()){
            if(a.key()==location){select(i);break;}
            ++i;
        }
    }
    string toggle(){
        auto a=article();if(!a)return {};
        if(!marks.erase(a->key()))marks.insert(a->key());
        if(savedOnly){auto old=current;filter("","",true);select(old);}
        string result;
        for(auto const& key:marks)result+=key+"\n";
        return result;
    }
};
} // namespace hypermenu::manual
