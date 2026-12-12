#include "changes.h"

namespace gh {

const std::vector<Change>& changes() {
    // Switched changes first, then additions. Keep both groups up to date.
    static const std::vector<Change> list = {
        {"Pay grows with skill", "Random jobs pay more as your skill level goes up, and never less than $25. Original: always the price of the parts plus 25%, as low as $2.", true},
        {"Bigger jobs at higher skill", "Random jobs with more broken and missing parts come along more often as your skill level goes up. Original: the same mix of jobs at every level.", true},
        {"Tidier customer requests", "Fixes the odd words in what random customers say, and names missing parts in one sentence instead of one line each. Original: the old wording.", true},
        {"Santa Sleigh in December", "The Santa Sleigh only comes in for random jobs in December. Original: all year round.", true},
        {"Longer career", "Each skill level needs story jobs, money and random jobs together, and owning lots of cars no longer counts. Original: any one goal moves you up.", true},
        {"Random jobs between story jobs", "After the first few story jobs, one or two random customers come in before the next story customer. Original: story customers one after another.", true},
        {"Tighter auctions", "Fewer bargains at the auction, and a little less for the cars you sell. Original: easy money from flipping cars.", true},
        {"Fairmont job pays less", "The Fairmont story job pays $4,000. Original: $12,555, a third of the whole story.", true},
        {"Job rules line", "The job box lists the extra rules of a job under the request: paint colour, budget and which tabs you may use. Original: no rules line.", true},
        {"Reward cars", "Now and then a story payoff, or a random customer short on cash, gives you a car in random condition. Original: no reward cars.", true},
        {"Extra paint colours", "Story rewards can unlock paint colours the original never had, like Barn Red from Old Hank, shown in an extra column on the Body Paint chart. Original: the 27 chart colours.", true},
        {"Paint finishes", "Body Paint has a finish button next to the brushes: Worn, Weathered and Rusty fade, dirty and rust the whole car; Metallic, Pearl and Matte change how the paint catches the light. Original: plain gloss paint only.", true},
        {"Two tone paint", "Body Paint has Roof and Lower buttons that spray the chosen colour on the roof or the lower body in one go. Original: brushes, whole parts or the whole car.", true},
        {"More stickers", "The decal catalog sells about 200 more stickers: emblems, animals, letters, numbers, stripes, flames, flags and holiday designs, and some only unlock through story jobs or rare customers. Original: the original sticker packs only.", true},
        {"Catalog bookmarks", "The decal catalog is sorted into sections with bookmarks along the bottom, marks newly unlocked packs NEW and shows how many copies you have. Original: one long list.", true},
        {"Special customers", "From Handy up, a rare customer now and then brings a one of a kind job, each only once, and leaves something for good: a sticker pack in the Catalog or the Pearl paint finish. Original: no such customers.", true},
        {"Aged cars", "Barn finds and some random customers bring cars in with worn, weathered or rusty paint, reward cars look as tired as their parts, auction cars look as tired as their parts and sell for less until repainted, and some customers want the Rusty rat rod look. Original: every car arrives in clean paint.", true},
        {"Dont ask again", "The Buy, Repair and Scrap boxes have a Dont ask again tick. Original: they always ask.", true},
        {"Autosaves and save slots", "The game keeps your last three finished jobs as autosaves, and the Esc menu has a Saves page with three slots of your own to save to and load from. Original: one save that always moves on.", true},
        {"Remember the view", "Each car keeps its last camera angle, zoom and tab, and gets them back when it returns to the workshop. Original: the view starts over every time.", true},
        {"More photos", "The Camera keeps taking photos past 1000 per mechanic. Original: it stops at 1000.", true},
        {"New faces", "Old Hank and Mrs. Pickett have faces of their own in the game style, and a new random customer turns up now and then. Original: the original 29 customer faces only.", true},
        {"Titles", "Story payoffs give your mechanic a title, shown on the sign-in screen in place of the skill. Original: skill only.", true},
        {"Job extras", "From Handy up, customers sometimes ask for more than repairs: a sticker, a paint colour, a bolt-on part fitted or taken off, or a deadline with a tip. Original: repairs only.", true},
        {"Chapter 2", "New story jobs after the first 31: Ranger Rita, Mrs. Pickett, a rival garage, Old Hank, a restoration, a race season and December jobs on the Sleigh. Original: the story ends after job 31.", true},
        {"Clearer sound", "Every sound and music track cleaned of hiss and rebuilt in full 48 kHz detail with AI (AudioSR). Original: the 22 kHz sounds.", true},
        {"Esc opens the menu", "Esc opens a menu with Resume, Settings and Quit, and pauses the clock. Original: Esc quits the game.", true},
        {"Turn the camera with the mouse", "Drag with the right mouse button to turn the view, and use the wheel to zoom. Original: arrow keys only.", true},
        {"Upscaled art", "Menus, screens and car textures drawn in 4x detail (the Artwork setting can also pick the old art). Original: the 640x480 art.", true},
        {"Your own cars in the game", "Cars you make in the Car Editor show up at the auction and in random jobs. Original: only the official cars.", true},
        {"Parts bin parts turn", "The part under the pointer in the Parts Bin turns round so you can see it from all sides. Original: the parts stand still.", true},
        {"Enhanced look", "All 14 official cars are remodelled with rounder panels, wheel arches and round tyres, keeping sharp creases where the car has them, and bolts that floated off their parts now sit on them. The 3D is lit with soft sky and ground light, a fill light and a faint sheen, and drawn with smooth edges. Original: the blocky cars, plain light and jagged edges.", true},
        {"Remodelled cars", "Open an official car in the Model Creator to remodel it: each of its pieces keeps its pictures, part and bolts, can be moved, sized and given more detail, and new shapes given one of its parts take that part and its look. Make Car saves it as that car in Enhanced. Original: the cars as they were.", true},
        {"Settings panel", "Window size, fullscreen, scaling, vsync, frame cap, volumes, artwork and this list, from the sign-in screen or the Esc menu.", false},
        {"Modern screens", "Any window size or fullscreen up to 4K, keeping the 4:3 shape, with sharp, smooth or pixel scaling.", false},
        {"Frame rate cap", "Limit the frame rate to 60, 75, 120, 144 or 240 fps.", false},
        {"Keyboard shortcuts", "1 to 4 pick the workshop tabs, W Workshop, B Catalog, L Car Lot, J Junkyard, A Auction, H Get A Job or Job Help, C Show Condition, P Photo Mode. Change any of them on the Settings Keys page.", false},
        {"Camera views", "F5 front, F6 side, F7 top, F8 low, Home back to the start view (keys can be changed). Click the middle mouse button on a part to zoom to it.", false},
        {"Photo mode", "P in the workshop shows the car over the whole screen with no buttons. Turn and zoom it, then Space or a click takes a clean photo with no logo. P or Esc goes back.", false},
        {"Sandbox", "Earning the Legend badge puts a Sandbox button next to that mechanic on the sign-in screen: a separate garage at Mekada with every colour, finish and sticker unlocked and a million dollars that tops itself up. The career save is never touched.", false},
        {"Achievements", "56 badges to earn, from your first job to Legend, with a box when you earn one. The Achievements tab in Garage Records shows each badge, its goal and the day you earned it. Secret ones stay hidden until earned. Older saves earn what they already show.", false},
        {"Garage Records", "The Esc menu has a Records page (or press R): Stats shows your time, jobs, cars, money and parts in two columns, and Photos is an album of every Camera shot, six a page. Click a photo to see it big, arrow keys step through them.", false},
        {"Parts Bin sorting", "Click Sort above the Parts Bin to sort it by name, condition or tab. Ctrl+click parts to pick several, then drag one of them onto Repair or Scrap to do them all at once.", false},
        {"Catalog helpers", "A Find box under the catalog lists every part whose name holds what you type, from all tabs (click it, or press / or Ctrl+F). On a job, Order Missing buys every part the job still needs that is not on the car or in the Parts Bin.", false},
        {"Comfort settings", "Settings has Pause When Away (the clock and auction stop while the game is in the background), Small Text (large makes hints and hover info bigger), Condition Colours (a colour blind set) and Ask Again (brings back boxes you ticked Dont ask again on).", false},
        {"Hover info", "Rest the pointer on a part, on the car or in the Parts Bin, to see its name, condition and what it is worth.", false},
        {"Condition colours key", "With Show Condition on, a key to the four colours sits under the car. The C key turns Show Condition on and off.", false},
        {"Scroll everywhere", "The mouse wheel scrolls the Parts Bin and turns catalog pages. Page Up and Page Down step the Parts Bin, catalog, junkyard, car lot and lists.", false},
        {"Car Editor", "From the sign-in screen: open any car, see its parts and save your own copy. Change names, prices, rules and bolts, with undo.", false},
        {"Import cars", "Bring in SpecEd, 3D Studio, Blender (glTF) and OBJ cars from the userdata/import folder.", false},
        {"Model Creator", "From the Car Editor: build cars from shapes and ready-made parts, with paint, finishes, mirror, extrude and blueprints. Linked sides change both sides at once, Snap lines pieces up, pieces can be smoothed and boxes rounded, outline shapes are drawn from points with round wheel arches cut out, and shell shapes blend cross sections into one smooth body. Their points can be dragged in the 3D view. Pieces that share a part name make one part of the car, any part can be saved as your own ready part, trims make several versions of a car from one model, a detail kit adds handles, mirrors, wipers, lights and more, sizes can be typed, with the car measured in feet and inches, and Make Car prices and bolts each part like similar official parts and says how long its jobs will be.", false},
        {"Windows version", "Runs on Windows as well as Linux, from one portable folder with shared saves.", false},
    };
    return list;
}

}  // namespace gh
