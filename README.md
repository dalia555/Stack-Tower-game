# Stack Tower – 3D Game

## Project Description
Stack Tower is a 3D stacking game developed using C++ and OpenGL with FreeGLUT.

The objective is to build the tallest possible tower by placing moving blocks on top of each other. Players must time their placements carefully because any part of a block that extends beyond the previous layer is cut off and falls as a fragment.

As the tower grows, the game becomes faster and more challenging.

## Features
- 3D tower built using OpenGL cubes.
- Moving blocks that alternate between the X and Z axes.
- Block placement with automatic overhang cutting.
- Falling fragments with gravity and rotation.
- Perfect placement detection and combo rewards.
- Special blocks: Normal, Fragile, Bonus, and Heavy.
- Wind effects that influence block movement.
- Tower stability system using center-of-mass calculations.
- Tower tilting and collapse physics.
- Increasing difficulty and movement speed.
- Dynamic camera movement and zoom.
- Blue-to-pink HSV color gradient.
- Ghost tower showing the best recorded tower.
- Best score saved to a file.
- Pause, restart, and game-over screens.

## Controls

| Key | Action |
|-----|--------|
| SPACE | Drop the moving block |
| P | Pause / Resume |
| R | Restart the game |
| ESC | Exit the game |

## Technologies Used
- C++
- OpenGL
- FreeGLUT
- GLU

## How to Run
1. Install C++ and FreeGLUT.
2. Open the project in Visual Studio.
3. Configure the OpenGL and FreeGLUT libraries.
4. Build the project.
5. Run the generated executable.

## Scoring System
- Each successfully placed block increases the score.
- Perfect placements increase the combo.
- Bonus blocks provide additional points.
- The best score is saved for future games.

## Game Objective
Build the tallest and most stable tower possible while avoiding failed placements and tower collapse.

## Project Title
Stack Tower – 3D Stacking Game

**Developed using C++ and OpenGL.**