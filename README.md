# K36 Pocket Lab

**25 offline games for the K36 handheld** · English · Русский · 简体中文

[**Download all 25 games**](https://github.com/gevara12/k36-pocket-lab/releases/latest/download/K36-Pocket-Lab.zip) · [Choose a single game](media/README.md) · [Release notes and checksums](https://github.com/gevara12/k36-pocket-lab/releases/latest)

<p>
  <a href="media/players.png"><img width="49%" src="media/players.png" alt="A squirrel lights a bulb at the Electrician player selection screen"></a>
  <a href="media/bridges.png"><img width="49%" src="media/bridges.png" alt="A truck tests a truss bridge. Colored dots show tension and compression."></a>
  <a href="media/memoriki.png"><img width="49%" src="media/memoriki.png" alt="A half-solved board of animal cards in Memory Pairs"></a>
  <a href="media/orbit.png"><img width="49%" src="media/orbit.png" alt="Planning two burns to reach a space station in Space Mail"></a>
</p>

Some rounds take a good eye. Others are easier with a pencil. Remember what moved on a shelf, find a cheaper way to lift a crate, or work out when to fire the engines to meet a space station.

The collection includes seven puzzle games and eighteen science games. Each science game has four chapters of ten challenges, with room to experiment. All 25 run directly from the card and share three local player profiles.

## Install on a K36

Built for **dArkOS on the 64-bit ARM K36** with a 640 × 480 display. The games use the firmware’s SDL2, KMS/DRM and ALSA support.

1. Download the [full ZIP](https://github.com/gevara12/k36-pocket-lab/releases/latest/download/K36-Pocket-Lab.zip) or [one game](media/README.md). GitHub’s automatic source archives contain the code only.
2. Unzip on your computer. Copy the **contents** into the card’s `EASYROMS/ports/` directory. Keep each `.sh` file beside its matching folder. Some unzip tools add an extra folder around the collection.
3. Eject the card safely, start the handheld and open **Ports**. Choose a game by its English title.

For example, installing [Electrician](https://github.com/gevara12/k36-pocket-lab/releases/latest/download/Electrician-K36.zip) gives you this layout.

```text
EASYROMS/
└── ports/
    ├── Electrician.sh
    └── pocket-electrician/
        ├── electrician
        └── licenses/
```

**Updating an existing install?** Back up the card first. Replace the launchers and executables, keeping each game’s `saves/` folder and the shared `ports/.pocket-lab/` directory. If you played an older build with different folder names, copy its `saves/` into the corresponding `pocket-<game>/` folder before the first launch. The games do not import or merge older folders automatically.

## Language and players

On **Who’s playing?**, press **Y** to cycle through English, Russian and Simplified Chinese. Highlight a slot and press **X** to give it a name, or **A** to play. The language and names carry over to the other games on the same card.

| On the name screen | Action |
| --- | --- |
| D-pad and **A** | Choose and enter a character, up to eight per name |
| **L1** / **R1** | Switch between Latin, Cyrillic, numbers and Pinyin |
| **Y** | Change case or show the next page of Chinese characters |
| **Select** | Show the previous page of Chinese characters |
| **X** | Erase the last letter or character |
| **Start** / **B** | Save / cancel |

For Chinese names, type a syllable without tones and choose a character from the bottom row. The offline keyboard includes over 3,700 common characters. Save an empty name to restore a numbered label. Progress stays with the slot when you rename it.

<details>
<summary>See the Russian and Chinese keyboards</summary>

<p>
  <img width="49%" src="media/keyboard-ru.png" alt="Cyrillic name entry with a D-pad">
  <img width="49%" src="media/keyboard-zh.png" alt="Chinese name entry showing candidate characters for ming">
</p>

</details>

During play, follow the button labels along the bottom. **Select** opens the rules, **Start** pauses a round and holding **Start + Select** together for about a second exits the game.

## One experiment to try

Open **Electrician**, choose a player and press **X** in the Circuits menu. Take a 6 V battery and two 12 Ω bulbs. Before switching from series to parallel, guess how much current the battery will supply. Double? Four times as much?

<details>
<summary>Check your prediction</summary>

In series, the resistances add up to 24 Ω. The battery supplies 6 ÷ 24 = **0.25 A**. In parallel, each bulb draws 6 ÷ 12 = **0.5 A**. Together they draw **1 A**, four times the original current.

<p>
  <img width="49%" src="media/comparison.png" alt="The same two bulbs draw 0.25 A in series and 1 A in parallel">
  <img width="49%" src="media/electrician.png" alt="A mixed circuit with 0.4 and 0.2 amp branches">
</p>

Now remove one bulb. Which arrangement keeps the other bulb lit?

</details>

Press **Y** in the Circuits menu to open **Apartment**. Twelve projects take you from one light to a three-room apartment with 18 loads, eight circuits, four times of day and a budget. Zoom in to change one room, then check the whole panel at the busiest time of day.

<p>
  <a href="media/floor.png"><img width="49%" src="media/floor.png" alt="Apartment plan with eighteen loads across six areas"></a>
  <a href="media/panel.png"><img width="49%" src="media/panel.png" alt="Full diagram with the morning current on eight circuits"></a>
</p>

The simulations simplify real systems for play. Electrician uses a teaching model with fixed voltage and resistive loads. Never use it to plan or install real wiring.

## Find a game

| If you like… | Try |
| --- | --- |
| Remembering details | Memory Pairs, Fireflies, What Changed?, Odd One Out |
| Planning your next move | Fifteen, Sokoban, Mirror Maze, Postbot |
| Making things work | Electrician, Harbor Crane, Clockmaker, Captain Archimedes, Plumber, Bridge Builder |
| Following light, sound and motion | Sunbeam, Sound Master, Space Mail |
| Exploring nature | Warm Home, Weather Planet, Molecule Factory, Mendel’s Garden, Living Island |
| Testing a hunch | Logic Gates, Probability Island, Black Box |

[**Browse all 25 games with screenshots and individual downloads →**](media/README.md)

## Build and test

The code is C++17 with SDL2. Use Docker Buildx with a Linux ARM64 builder or ARM64 emulation. Run from the repository root.

```sh
docker buildx build --platform linux/arm64 --output type=local,dest=dist .
```

The build compiles the games, tests all three languages with virtual controls, checks profile compatibility and launches the unpacked games against a virtual ALSA device. It exports 25 individual ZIPs, the collection ZIP and `SHA256SUMS` into `dist/`. For a smaller builder, add `--build-arg JOBS=1` before the final dot.

- [Game catalog](catalog.tsv) maps launchers to the three source families.
- [Translations](locales/text.tsv) use Russian source text, English and Simplified Chinese in that order. [The preparation step](tools/prepare.py) builds the language tables, Pinyin index and font atlases.
- [Shared code](shared/) handles text, language selection, profile names and the on-screen keyboard.
- [Dependency notices](licenses/) cover SDL2, stb, DejaVu, Noto CJK and ICU. The same notices ship with each game.

For a bug report, include the game, chapter, language, firmware and steps to reproduce it. Crop out any player names you want to keep private.
