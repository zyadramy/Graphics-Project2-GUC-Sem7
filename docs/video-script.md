# Video script (VD0)

What the PDF asks for (p4-5): a **2 to 5 minute** screen recording of the game with a **voiceover** that gives
(1) a description of the game, (2) its aim and (3) how to play it, in this order:
university name and logo, course name and semester, project name, students' names, the content, thank you.

Planned length: **3:45** (cards 0:20, game 3:20, thank you 0:05).

## Cards

The cards are in [video/cards/](video/cards/) as 1920x1080 PNGs, with their SVG sources next to them.

| # | Section | Time | Card | Notes |
|---|---|---|---|---|
| 1 | University name and logo | 0:00-0:05 | `01-university.png` | German University in Cairo, with the GUC logo |
| 2 | Course name and semester | 0:05-0:10 | `02-course.png` | DMET 502 Computer Graphics, Winter 2026 |
| 3 | Project name | 0:10-0:15 | `03-project.png` | The game's name over the living room |
| 4 | Students' names | 0:15-0:20 | `04-team.png` | Gráficos Rápidos and the 4 students |
| 5 | The game (below) | 0:20-3:40 | - | The recording with the voiceover |
| 6 | Thank you | 3:40-3:45 | `06-thank-you.png` | Also the credits: CC-BY models need their authors named |

The script's defaults are the real team name, students and credits. To change any of them, or the game's name (from the repo root):

```text
powershell -ExecutionPolicy Bypass -File tools\make_video_cards.ps1 -TeamName "Our team" -Students "Name 1","Name 2","Name 3","Name 4"
```

- `-GameName "..."` changes the title on cards 3 and 6. "Nobody Home" is a working title: the team can pick another.
- `-Credits "line 1","line 2",...` replaces the credit lines. The default lines name every CC BY model's title and author (the player and the 5 bedroom toys, as in `assets/README.md`), then Poly Haven and the libraries: a new CC BY model needs its own line.
- The backgrounds are renders of the theme mock-ups (real Poly Haven models, not our game yet).
  Once the rooms are built, take a screenshot of each and run the script with
  `-LivingRoomImage shot1.png -BedroomImage shot2.png`.

## The game: what to show and what to say

The keys are the draft key map (team decision T3): change the lines if the keys change.
A voiceover runs at about 150 words a minute, so each line fits its slot. Reword freely, but keep it short.
Record in third person unless the row says otherwise: the player model is part of what is graded.

| Time | On screen | Voiceover |
|---|---|---|
| 0:20-0:45 | Living room, third person: the player stands in the moonlight, then walks slowly towards the coffee table | "This is Nobody Home, a 3D horror exploration game made in modern OpenGL for DMET 502. The family who lived in this house disappeared years ago, and nobody has been inside since. Tonight, you go in with nothing but the light from your phone." |
| 0:45-1:00 | Pan across the room: the rocking chair, TV, picture frame and mantel clock | "Your aim is to find out what happened here. Each room hides four strange objects: inspect all of them, in the living room and in the child's bedroom." |
| 1:00-1:25 | Walk with W, A, S, D; turn and look up and down with the arrow keys; walk into a wall and stop | "Walk with W and S, and step sideways with A and D. The arrow keys turn you and let you look up and down. The walls keep you inside the room." |
| 1:25-1:35 | Stand far from the rocking chair and press E: nothing happens. Walk up to it, face it, press E | "Press E to inspect an object, but only when you are close enough and looking at it." |
| 1:35-2:05 | The four Scene 1 interactions: the chair rocks, the TV flickers on, the picture frame slides aside to show the message, the mantel clock grows with each chime. Each time the camera moves in and returns, and the object resets | "The camera moves in so the object fills the screen, then the object comes alive: the chair rocks, the TV flickers on, the painting slides aside to reveal a message, and the clock grows with every chime. When it ends, the camera returns and everything goes back to how it was." |
| 2:05-2:25 | Press T, F and G: the Top, Front and Side buttons light up, and the player keeps walking in each. Press P to return, then P again for first person | "The buttons at the bottom show the whole room from the top, the front and the side, and you can keep moving in each view. P switches between first and third person." |
| 2:25-2:45 | Press 7, 8 and 9 to turn each light off and on, then L | "Three lights fill the house: the moonlight through the window, the oil lamp on the table, and your phone's light, which follows you. Each one can be switched off to see what it does, and L changes their colours." |
| 2:45-3:15 | Press 2: the child's bedroom. The four Scene 2 interactions: the music box spins, the football rolls, the jack-in-the-box springs up, the desk lamp turns on and shifts colour | "Press 1 or 2 to move between the rooms at any time. In the child's bedroom, the music box spins as it plays, the ball rolls across the floor, the jack-in-the-box springs out, and the desk lamp shifts colour." |
| 3:15-3:35 | Press H: the camera shakes, the lights flicker and turn red, the rocking horse rocks and the doll turns by itself. Press H again: back to normal | "And if you are brave enough, press H. The camera shakes, the lights fail, and the house starts to move on its own. Press H again to bring it back." |
| 3:35-3:40 | Press 1: back in the living room, the player looks at the picture frame's message | "What happened to the family? Find all eight objects." |

Bonus (cut the line if the sounds aren't done): add "Every step, door and chime has its own sound." to the 1:00 row.

## Production checklist

| Step | Who | Tool and settings |
|---|---|---|
| Script and cards (this file) | C (VD0) | |
| Gameplay recording | D (VD1) | OBS Studio (free), 1920x1080, 60 fps, game window only, no system sounds |
| Voiceover | C (VD2) | Any microphone in a quiet room, recorded separately from the gameplay, reading from the table above |
| Edit | C (VD3) | Any editor that takes PNG and audio, e.g. Clipchamp (built into Windows 11) or DaVinci Resolve. Each card 5 s with a short fade |

- [x] Real team name and student names on card 4
- [x] Credits complete on card 6: the 6 CC BY authors, Poly Haven and the libraries
- [ ] Recording shows every row above, in both rooms, mostly in third person
- [ ] Each E is shown once out of range (nothing happens) and then in range
- [ ] Final length between 2 and 5 minutes
- [ ] Intro sections in exactly the required order
- [ ] Uploaded, with a link the instructors can open
