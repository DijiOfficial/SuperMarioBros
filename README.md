# Super Mario Bros. in C++

**A remake of Super Mario Bros. (NES, 1985) in C++20, built on Nameless, my own game engine on top of [SFML 3](https://www.sfml-dev.org). All 32 levels are in, plus a level editor to build and play your own.**

<p align="center">
  <img src="GitHubAssets/BowserGif.gif" width="800" alt="Fire Mario beating the 1-4 Bowser with fireballs, revealing a Goomba in disguise">
  <br><em>Beating the 1-4 Bowser with fireballs: he was a Goomba all along</em>
</p>

### [▶ Play it in your browser](https://dijiofficial.github.io/MyPortfolio/Projects/SMB.html) · [⬇ Download for Windows](../../releases)

---

## Contents

- [The game](#the-game)
  - [Why Mario?](#why-mario)
  - [What's in it](#whats-in-it)
  - [Controls](#controls)
- [The level editor](#the-level-editor)
  - [The menu bar](#the-menu-bar)
  - [Editor controls](#editor-controls)
- [Running it](#running-it)
- [Under the hood](#under-the-hood)
  - [Recreating the original](#recreating-the-original)
  - [The Nameless engine](#the-nameless-engine)
  - [The engine loop](#the-engine-loop)
  - [The physics engine](#the-physics-engine)
  - [Rendering](#rendering)
  - [Going data-driven](#going-data-driven)
  - [Other systems worth a look](#other-systems-worth-a-look)
- [What's next](#whats-next)
- [Credits and references](#credits-and-references)

---

# The game

## Why Mario?

Nameless was meant to improve on the engine before it in one area above all: **physics**. I wanted to make a physics-based 2D platformer, and the platformer everyone knows is Super Mario Bros. so it was the obvious pick.

The game also had to feel like the original, not just look like it. So every level, enemy and number was checked against the NES version: the disassembly, frame data and level maps. Where no source had the answer, it came down to trial and error (see [Recreating the original](#recreating-the-original)).

## What's in it

- **All 32 levels**, from 1-1 to 8-4, with the original layouts and enemy placements.
- **Every warp:** pipes into bonus rooms and back, vines up to coin heaven, and both warp zones (1-2 and 4-2).
- **The maze castles** (4-4, 7-4 and 8-4) loop you back if you take the wrong path, including the three-check version in worlds 7 and 8.
- **Bowser** at the end of every castle: hammers, fire breath, the bridge and the axe. Beat a fake Bowser with fireballs and he turns back into the enemy he really was, just like in the original.
- **Hard mode** from world 5 on, as in the original: shorter lifts and extra enemies.
- **The full cast:** Goombas, Koopas and Paratroopas, Buzzy Beetles, Piranha Plants, Hammer Bros, Lakitu and Spinies, Bloopers, Cheep Cheeps (swimming and flying), Bullet Bills, Podoboos and fire bars.
- **Power-ups:** mushroom, fire flower, star and 1-up, plus coins, hidden blocks, springboards, lifts, balance lifts and checkpoints.
- **Themes:** day, night, underground, underwater and castle palettes, including the snowy backgrounds.

| | |
|:-:|:-:|
| <img src="GitHubAssets/TitleScreenGif.gif" width="400" alt="Title screen and the start of 1-1"> | <img src="GitHubAssets/Gameplay11Gif.gif" width="400" alt="Mario grabbing a mushroom in 1-1"> |
| *The title screen* | *Mushroom in 1-1* |
| <img src="GitHubAssets/FireMarioGif.gif" width="400" alt="Fire Mario grabbing a fire flower and throwing fireballs in 1-2"> | <img src="GitHubAssets/StarGif.gif" width="400" alt="Star Mario running through enemies in 1-2"> |
| *Fire flower* | *Star power* |
| <img src="GitHubAssets/BonusRoomGif.gif" width="400" alt="Going down a pipe into a bonus room"> | <img src="GitHubAssets/WarpZoneGif.gif" width="400" alt="The 1-2 warp zone"> |
| *Bonus rooms* | *The 1-2 warp zone* |
| <img src="GitHubAssets/Platforms13Gif.gif" width="400" alt="Jumping across the treetops of 1-3"> | <img src="GitHubAssets/FireBarGif.gif" width="400" alt="Dodging fire bars in 1-4"> |
| *Treetops and lifts in 1-3* | *Fire bars in 1-4* |
| <img src="GitHubAssets/FlagpoleGif.gif" width="400" alt="Sliding down the flagpole"> | <img src="GitHubAssets/VineGif.gif" width="400" alt="Climbing a vine to coin heaven"> |
| *The flagpole* | *A vine up to coin heaven* |
| <img src="GitHubAssets/UnderwaterGif.gif" width="400" alt="Swimming in an underwater level"> | <img src="GitHubAssets/NightLevel.png" width="400" alt="A night level"> |
| *Swimming* | *Night palette* |

## Controls

| Action | Keyboard | Controller |
|---|---|---|
| Move | A / D or ← / → | D-pad |
| Jump (hold to jump higher) | W, ↑ or Space | A or D-pad ↑ |
| Run / Fireball | Left Shift (fireball also on C) | X (fireball also on B) |
| Crouch / Enter a pipe | S or ↓ | D-pad ↓ |
| Climb a vine | W / S or ↑ / ↓ | D-pad ↑ / ↓ |
| Pause | Enter or Esc | Start or Back |
| Menus | W / S or ↑ / ↓, Enter to confirm | D-pad, A or Start to confirm |

---

# The level editor

The editor started as a tool for me. Typing 32 levels into data files by hand, tile by tile, was not going to happen, so I built an editor to make them faster.

It ended up good enough that I made it a full part of the game, so players can build their own levels with the same tiles, enemies and rules as the real ones. Think Super Mario Maker on the NES. Every original level can be loaded, changed and saved as your own.

| | |
|:-:|:-:|
| <img src="GitHubAssets/EditorLoadMenuGif.gif" width="400" alt="Loading a level from the editor menu"> | <img src="GitHubAssets/EditorBuildGif.gif" width="400" alt="Placing blocks and pipes from the block palette"> |
| *Loading one of the original levels* | *Building with the block palette* |
| <img src="GitHubAssets/EditorSaveGif.gif" width="400" alt="Naming a level with the on-screen keyboard"> | <img src="GitHubAssets/EditorThemeGif.gif" width="400" alt="Switching the area theme"> |
| *Saving with the on-screen keyboard* | *Switching themes* |

<p align="center">
  <img src="GitHubAssets/PlayTestGif.gif" width="800" alt="Play testing a level from the editor">
  <br><em>Play testing straight from the editor</em>
</p>

- **Play testing:** press Play to drop Mario into the level right where you are, warps and bonus rooms included, then jump straight back into editing.
- **Warps:** place a pipe, pick where it goes (a new bonus room, an existing map or another level) and set where Mario comes back out.
- **Moving lifts, balance lifts, fire bars and maze loops**, each with their own direction, range or path.
- **Works fully on a controller,** including naming your level with an on-screen keyboard.
- **Never refuses silently:** if the editor won't do something (like saving a warp without a way back), it tells you why on screen.

## The menu bar

Move the cursor to the top of the screen to reach the two menu bars. The top row handles the level itself, the bottom row holds the building tools.

| | Button | What it does |
|:-:|---|---|
| <img src="SuperMarioBros/Resources/graphics/level_editor_download.png" width="32" alt=""> | **Load** | Opens the list of saved levels, the 32 originals included, to edit one. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_save.png" width="32" alt=""> | **Save** | Names and saves your level with the on-screen keyboard. Asks before overwriting an existing one. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_play.png" width="32" alt=""> | **Play** | Starts a play test from where the cursor is. Press Start or Esc to stop and get back to editing. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_music.png" width="32" alt=""> | **Music** | Picks the music for the current area (overworld, underground, castle and so on). |
| <img src="SuperMarioBros/Resources/graphics/level_editor_camera_unlocked.png" width="32" alt=""> | **Camera lock** | Bonus rooms and exit areas only. Locked (red), the camera stays still like in the original's bonus rooms; unlocked, it follows Mario. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_exit.png" width="32" alt=""> | **Exit** | Leaves the editor and goes back to the main menu. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_item1.png" width="32" alt=""> | **Blocks** | Opens the block palette: ground, bricks, ? blocks, pipes, coins, lifts, fire bars, flagpole and everything else that isn't an enemy. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_enemies.png" width="32" alt=""> | **Enemies** | Opens the enemy palette, from Goombas to Bowser. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_background.png" width="32" alt=""> | **Background** | Picks the scenery drawn behind the level: hills, clouds, trees, castle walls and so on. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_theme.png" width="32" alt=""> | **Theme** | Switches the area's colour palette: day, night, underground, underwater or castle. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_hard_off.png" width="32" alt=""> | **Hard mode** | Grey means off, red means on. Turns the level's hard mode on, so the enemies you mark as hard-mode-only show up and the lifts behave as in worlds 5 to 8. |
| <img src="SuperMarioBros/Resources/graphics/level_editor_cover_everything.png" width="32" alt=""> | **Cover mode** | Black and white blocks hide parts of the background. With the plain icon, a cover hides everything under it like a normal tile. With the pipe icon, it only covers the background and stays behind the level, so things like pipes can sit in front of it. |

## Editor controls

| Action | Keyboard | Controller |
|---|---|---|
| Move the cursor | W A S D or arrow keys | D-pad |
| Place / Select | Enter | A |
| Back / Close a menu | Esc | B |
| Delete what's under the cursor | Backspace | X |
| Copy the block under the cursor | | Y |
| Cycle through blocks | | LB / RB, LT / RT |
| Open the blocks menu | | Back |
| Open the save menu | | Start |
| Stop play testing | Enter or Esc | Start or Back |

---

# Running it

> **Note:** in the browser version, saving custom levels and high scores may not work properly yet. Uploading and loading custom levels will be integrated soon.

- **In the browser:** [play it on my portfolio](https://dijiofficial.github.io/MyPortfolio/Projects/SMB.html).
- **On Windows:** download the latest build from the [Releases page](https://github.com/DijiOfficial/SuperMarioBros/releases/tag/v2.0), unzip it and run `SuperMarioBros.exe`.
- **From source:** clone the repository, open `SuperMarioBros.sln` in Visual Studio 2022 or your IDE of choice and build the `SuperMarioBros` project in `x64`. SFML 3 and the JSON library are already in `3rdParty`.

---

# Under the hood

This part is for the curious: how the game was researched, how the engine under it works, and the mistakes made along the way. Each section can be expanded.

## Recreating the original

<details>
<summary>How the levels, movement and enemies were matched to the NES version</summary>

<br>

The goal was to match the original's behaviour without copying any code. The main sources were:

- **The SMB disassembly** ([SMBDIS.ASM](https://gist.github.com/1wErt3r/4048722)) for enemy data, hitboxes and special rules.
- **[SMBpedia](https://simplistic6502.github.io/smb1_tll/smbpedia_movement.html)** and **[Data Crystal](https://datacrystal.tcrf.net/wiki/Super_Mario_Bros.:Notes)** for movement speeds and jump physics.
- **Full level maps** to check layouts tile by tile.

### Trial and error

The sources didn't have everything, and early on I didn't know where to look, so a lot of it started as trial and error: tweak a number, play, compare with the original, repeat.

Gravity is the best example. Mario's world has far more gravity than you'd guess. In this game it's **2940 pixels per second squared**, almost 59 blocks per second squared. If a block were a metre, that would be about six times Earth's gravity. Mario only gets his floaty jump because holding the jump button lowers his gravity while he's going up. Assuming mario is about 1m80, that would still put the gravity at 3 times earth's gravity!

### Units, and a mistake

The NES draws 16-pixel tiles at 60 frames per second. My tiles are **50 pixels**, because I like round numbers.

That turned out to be a mistake. 50 / 16 means 1 NES pixel is **3.125** game pixels, so every sprite, hitbox and speed taken from the original has to be converted with an awkward factor. Tiles of **48 pixels** (a clean 3× scale) would have made every conversion a whole number and saved a lot of headaches.

NES speeds are in 1/16 of a pixel per frame, so they convert straight to pixels per second. Mario's walking cap of 1.5 NES pixels per frame becomes 280 px/s, and his running cap 470 px/s.

### Hitboxes

Mario and every enemy use the original bounding boxes (`BoundBoxCtrlData` in the disassembly). Small Mario is 10×12 NES pixels and Big Mario 12×24, which is why stomps and near-misses feel right.

</details>

## The Nameless engine

<details>
<summary>The engine behind the game, and what's new since the last one</summary>

<br>

Nameless is the third engine I've built:

1. **[Diji-Engine](https://github.com/DijiOfficial/Diji-Engine)**, the engine behind my [Pac-Man](https://github.com/DijiOfficial/Diji-Engine#pac-man).
2. **[SFML-Engine](https://github.com/DijiOfficial/SFML-Engine)**, a rewrite on SFML with a Unity-style update pipeline.
3. **Nameless**, built alongside this game: every time Mario needed something, the engine got it.

It follows the [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) and patterns from [Game Programming Patterns](https://gameprogrammingpatterns.com/), with ideas taken from Unity (the component pipeline) and Unreal (events, interfaces and input).

### What's new compared to SFML-Engine

| System | SFML-Engine | Nameless |
|---|---|---|
| **Physics** | Simple box overlap checks in one singleton | A full 2D physics engine: rigid bodies, SAT, two AABB trees, sleeping, triggers, friction ([details](#the-physics-engine)) |
| **Game loop** | Fixed-step updates | Physics, sleeping and timelines built into the loop, plus interpolated drawing so it's smooth at any refresh rate |
| **Rendering** | Every object drawn every frame | Render chunks, layer-by-layer drawing, a draw cache, sprite batching and pixel snapping |
| **Textures** | Copied into each object | Shared through a flyweight handle, loaded once |
| **Animation** | Basic sprite swapping | Sprite sheet animations, plus **timelines** for keyframed movement (bumped blocks, popping coins, power-ups rising, Piranha Plants, the flagpole) |
| **Events** | Typed events | Same events, plus a **registry** that cleans up listeners when objects die |
| **Interfaces** | None | An **interface registry**, so game code can ask "is this object bumpable?" without knowing its type |
| **Timers** | Timer manager | Same timers, plus "next tick" callbacks |
| **UI** | Text and shapes | Self-sizing **panels** that frame whatever text is on screen |
| **Data** | Hard-coded values | A JSON loader; every tuning value and level lives in data files |

</details>

## The engine loop

<details>
<summary>Every step of a frame, from input to cleanup</summary>

<br>

<p align="center">
  <img src="GitHubAssets/PipelineNameless.png" width="420" alt="Nameless engine loop">
</p>

Steps marked **NEW** didn't exist in SFML-Engine.

- **Pause check:** while the game is paused, only input and rendering run, which is how the pause menu works.
- **Fixed update:** physics runs at a fixed 60 steps per second, no matter the frame rate. On a slow frame it runs several times to catch up; on a fast one it may not run at all.
- **Interpolation alpha:** how far the frame is between two physics steps. Moving objects are drawn between their last two physics positions, so movement stays smooth on a 144 Hz or 240 Hz screen.
- **Game logic:** timers, then `Update`, then timelines, then callbacks queued for the next tick, then `LateUpdate` (where the camera follows Mario).
- **Scene render:** the background, then only the visible chunks, layer by layer, then the HUD on top.
- **End of frame:** scenes are switched and objects destroyed here, never in the middle of a frame, so nothing disappears while something else is still using it.

```cpp
if (pause.GetIsPaused())
{
    renderer.Render();
    continue;
}

lag += deltaTime;
while (lag >= FIXED_TIME_STEP)
{
    sceneManager.FixedUpdate();
    lag -= FIXED_TIME_STEP;
}

time.SetFixedTimeAlpha(lag / FIXED_TIME_STEP);
sceneManager.Update();
sceneManager.LateUpdate();

renderer.Render();

sceneManager.EndFrameUpdate();
```

</details>

## The physics engine

<details>
<summary>A 2D physics engine built from scratch</summary>

<br>

### Why not Box2D?

I could have used [Box2D](https://box2d.org). But where's the fun in that? So I built my own from scratch.

Now I understand why using Box2D would have been the safer choice. Good resources on writing a physics engine are hard to find, so it took a lot of research and fixing problems one by one as they came up. But I can now say I built a 2D physics engine that runs a whole Mario game.

The starting point was Two-Bit Coding's [Let's Make a Physics Engine](https://www.youtube.com/watch?v=lzI7QUyl66g&list=PLSlpr6o9vURwq3oxVZSimY8iC-cdd3kIs) series. From there it grew to fit what a platformer needs.

### One physics step

1. **Predict:** every moving collider works out where it wants to be at the end of the step, from its velocity, gravity and forces.
2. **Broad phase:** two dynamic AABB trees find which pairs might touch. One tree holds the level (static), the other the moving objects. Checking every object against every other one would be far too slow with thousands of tiles.
3. **Narrow phase:** the Separating Axis Theorem (SAT) checks the actual shapes of each pair and gives the collision normal and depth.
4. **Collision events:** collisions and triggers (like a coin or a pipe entrance) are turned into enter, stay and exit events for the gameplay code.
5. **Resolve:** colliders are pushed out along the normal, and friction is applied.
6. **Fixed update:** gameplay code that needs physics timing runs here.
7. **Sleep check:** objects that have barely moved for a while are queued to sleep.

### Problems worth mentioning

- **Tile seams (a.k.a. corner sticking):** a level is a grid of separate boxes. A box sliding along the floor can catch on the edge between two tiles, as if hitting a tiny wall. Collisions with aligned boxes are filtered out so Mario slides across a floor made of hundreds of tiles as if it were one.
- **Sleeping:** idle objects (enemies off screen, blocks nobody touches) are put to sleep and skipped until something wakes them, so a level full of objects costs almost nothing.
- **Moving platforms:** lifts move objects standing on them without pushing them through walls, and friction carries Mario along.
- **Hitbox size vs sprite size:** hitboxes follow the original's boxes, not the sprites, so they're smaller than what you see. That's what makes near-misses feel fair.

</details>

## Rendering

<details>
<summary>Chunks, layers, batching and pixel snapping</summary>

<br>

Rendering saw some improvements over previous generations, and the focus was on performance. It is well known that games run in two parts, the logic and the rendering. Having the left rendering behind it was no surprise when drawing big levels would cause massive frame drops. And so I set out to optimize rendering through various techniques:

- **Render chunks:** the world is split into chunks, and only the chunks the camera can see are drawn.
- **Layer by layer:** objects are drawn one layer at a time across all visible chunks, so draw order stays right even when a sprite crosses a chunk border.
- **Draw cache:** the list of what to draw is rebuilt only when the visible chunks change, not every frame.
- **Sprite batching:** sprites that share a texture are merged into a single draw call.
- **Pixel snapping:** the camera snaps to whole screen pixels. Without it, tiles drawn at fractional positions left thin seams between them while scrolling.
- **Palettes:** day, night, underground, underwater and castle colours are swapped from palette data, like on the NES.
- **Self-sizing panels:** menu backgrounds measure the text they hold every frame and resize to fit, so menus never need hand-placed boxes.

</details>

## Going data-driven

<details>
<summary>Why the game moved from code to data, and where it goes next</summary>

<br>

### Why

At first, values like Mario's speed or a Goomba's hitbox lived in the code. Every tweak meant a rebuild, and with movement tuned by trial and error that was a lot of rebuilds, especially if the data lived in the header file! And the level editor needed levels to be data in the first place.

So the game moved to data:

- **Every tile, enemy and setting** (speeds, timings, hitboxes, sounds, menu layout) lives in JSON files in `Resources/data`. Changing a number needs a restart, not a rebuild.
- **Each value is defined once.** If two things share a value, they read it from the same place.
- **Levels** are text files where each cell is a 3-digit tile id, so they're easy to read, compare and generate. The editor reads and writes the same format the game loads.

### Next step: ECS

The natural follow-up is an **Entity Component System**. Right now the data says *how* an object behaves (its numbers), but code still decides *what* an object is: which components a Goomba has is written in C++.

With an ECS, an entity is only an id, its components are plain data, and systems process every entity that has the components they care about. A Goomba would be fully described in a data file: "a sprite, a collider, a walker, and stompable". New enemies could be made without writing code, and components of the same type stored side by side in memory are much faster to process.

</details>

## Other systems worth a look

<details>
<summary>Smaller systems that made the game possible</summary>

<br>

- **Seamless music:** tracks are streamed with loop points set in samples, so the intro plays once and the loop never has a gap.
- **Input:** the command pattern maps keys and buttons to actions, per scene. Pressed, held and released states are tracked separately, so the same button can start a jump and end it early.
- **Controllers:** XInput controllers are supported. Empty controller slots are only checked once a second, because asking Windows about an empty slot is slow.
- **Scene loading:** scenes are built by registered loaders. Switching scenes resets input, timers, physics and timelines in one place, so nothing from the old scene leaks into the new one.
- **Templates:** objects like coins or enemies are cloned from templates, so building a level with hundreds of them is fast.
- **Performance:** in a quick profile, the game's own code took under 1% of the frame time. The rest was the graphics driver waiting on the screen.

</details>

---

# What's next

- **Corner correction:** when Mario's head clips the corner of a block by a pixel or two, he currently bumps it and loses his jump. In the original he gets nudged sideways past the corner and keeps his momentum. The same should happen here.
- **Sharing custom levels online:** let the editor upload levels to an online database and download other players' levels, Mario Maker style.
- **ECS:** entities fully described in data (see [Going data-driven](#going-data-driven)).
- **C++20 modules** to cut build times.
- **Building levels on worker threads.**

---

# Credits and references

*This is a non-commercial fan project made to learn game and engine programming. Super Mario Bros., its characters, graphics and music belong to Nintendo.*

**Research**
- [SMB disassembly (SMBDIS.ASM) by doppelganger](https://gist.github.com/1wErt3r/4048722)
- [SMBpedia movement notes](https://simplistic6502.github.io/smb1_tll/smbpedia_movement.html)
- [Data Crystal: Super Mario Bros. notes](https://datacrystal.tcrf.net/wiki/Super_Mario_Bros.:Notes)
- [Let's Make a Physics Engine](https://www.youtube.com/watch?v=lzI7QUyl66g&list=PLSlpr6o9vURwq3oxVZSimY8iC-cdd3kIs) by Two-Bit Coding

**Libraries**
- [SFML 3](https://www.sfml-dev.org) for windowing, graphics, audio and input.
- [nlohmann/json](https://github.com/nlohmann/json) for the data files.
- [Press Start 2P](https://fonts.google.com/specimen/Press+Start+2P) font (SIL Open Font License).

**My previous engines**
- [SFML-Engine](https://github.com/DijiOfficial/SFML-Engine)
- [Diji-Engine and Pac-Man](https://github.com/DijiOfficial/Diji-Engine)

**Inspiration**
- [Game Programming Patterns](https://gameprogrammingpatterns.com/) by Robert Nystrom
- [Unity](https://unity.com) and [Unreal Engine](https://www.unrealengine.com)
- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
