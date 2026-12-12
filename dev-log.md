# Development Log

## 14.09.2026

### Current state

- Basic Mandelbrot rendering
- Window resizing
- Zooming and panning

### Challenges I encountered

- Getting SDL to work
- Figuring out a reliable way to store the current view and map pixels to their actual coordinates
- When I first added window resizing, rendering became very laggy and slow, so I moved the fractal calculation to a separate thread
- This meant I had to learn about mutexes, threading, condition variables, generation numbers, task cancellation, and how to prevent the pixel data from being corrupted
- After adding all these features, the code had become quite messy, so I had to clean it up and reorganize it

### Next up

- Make the fractal calculation multithreaded
- Precompute coordinate arrays more efficiently

## 22.09.2026

### What I did

- Created benchmark program to measure mean time
- Made fractal calculation multithreaded
- Removed task cancellation because it complicated things too much and was also bad for performance
- Made zooming centered on mouse
- Made coloring use smooth iteration to hide the iteration bands a little bit
- Optimized by removing unnecessary square root when iterating

These changes made the renderer 16× faster in my benchmark.

### Chalenges I encountered

- The image was glitching when resizing the window because of a race condition, so it would display an old image with the new dimensions
- When splitting the image into regions it would leave a black margin on the left and bottom side of the image, because of a rounding error

### Next up

- Rewrite coloring algorithm to use a cycling palette, so it could display shapes to infinity
- Dynamic max iterations, so it would compute more as needed when zooming in
- Automatic worker threads number based on the cpu threads
- Further optimizations

## 04.10.2026

### What I did

- Added the foundation of a color palette system that can be expanded later
- Fine-tuned smooth iteration coloring until the visible iteration bands disappeared completely
- Made the number of worker threads automatically depend on the available CPU threads
- Added a basic logging system
- Added cardioid and period-2 bulb checks before performing the iteration calculation, which can make rendering up to 2× faster in some cases

### Chalenges

- Fixed a bug that caused a circular region to appear around the fractal due to negative smooth iteration values, now it's clamped to non negative values

### Next up

A new chapter in the life of the renderer

- Add arbitrary-precision arithmetic to enable extremely deep zooming
- Implement perturbation theory and optimize it with SIMD for further performance
- Add headless image and possibly video rendering

## 12.12.2026

### What I did

- Completely restarted the project because the old implementation had become too messy, and separating its different components would have been increasingly difficult
- Set up the new project with SDL3 (for window and texture handling) and Dear ImGui (for the GUI)
- Created the basic core and GUI structure, separating responsibilities to make the code easier to maintain and extend
- Created a basic GUI window displaying the Mandelbrot fractal in the background, with a temporary ImGui test window
- Moved Mandelbrot generation to a separate thread to prevent it from blocking the main thread

### Chalenges

- Had to put a lot of thought into how the different components should communicate with each other, including what data they should return and how responsibilities should be divided

### Next up

- Split gui.cpp into smaller, more manageable units
- Finish implementing user interactions (resizing, zooming, and panning)
- Implement smooth zoom animations
- Create the foundation of the main interface