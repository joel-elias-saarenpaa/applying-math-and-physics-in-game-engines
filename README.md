# Applying Math and Physics in Game Engines

## Description

- KAMK-course
- Modern functional C++ (math lib)
- Numerical differentiation and integration through programming
- Programming basic linear algebra operations
- Applying linear algebra: collision detection
- Forces, acceleration and impulse
- Circular and rotational motion in code
- Rigid body mechanics (collision detection and response, plus integration with bodies that have mass)

## Tools 

- C++
- CMake
- mikroplot
- ImGui
- Git

## Problems, Solutions, and Lessons Learned

### Integration of Small Derivatives

Problem:

Computational numbers have a decimal limit of machine epsilon, and so are rounded up to the smallest decimal point.
This means the value is inprecise to a degree. This starts to matter when we divide numbers with small values.
For example, if 100/0.01 is 10000, the smaller the divisor is (0.01), the more its precision matters for the correct result.

In real-time physics, calculations are made frame-by-frame. This means there exists a delta-time between the frames, which can vary in size.
Integrating values over these frames means that we need to approximate what happened between the last frame and this frame.
The bigger the timestep is, the more the program is then incorrect about the integrated value.

Numerical differentiation in computational integration over frames uses this delta-time as a divisor. 
This means we arrive at a dilemma, where delta-time needs to be big enough to avoid the error from machine epsilon, but small enough to avoid inaccuracy in approximation between frames.

Solution:

The fix is not to find a magic delta-time, but to decouple the physics to its own step:

```
accumulator += dt;
while (accumulator >= fixed_dt) {    // e.g. fixed_dt = 1.0f/60.0f "physics step"
    step(fixed_dt); 
    accumulator -= fixed_dt;
}
```

### Spiral of Death

Problem:

As delta-time between frames varies, one frame might suddenly take a very long time. The physics step accumulator now has to "catch up" and run many iterations. Because this takes a lot of time, this frame now takes longer to finish. The next frame's delta-time is therefore even bigger, causing the accumulator to grow and require even more physics steps. Thus each frame requires even more steps than the last and the physics loop never catches up.

Example:

- physics step            = 1.0/60.0 = 16.7ms
- physics step cost       = 20ms
- sudden frame dt spike   = 100ms

Sudden 100ms spike means 6 physics steps are needed (frame dt/physics step == 100/16.7), costing 6 * 20ms = 120ms of computation. 120ms then requires 120/16.7 = 7 physics steps to catch up.

Solution:

The solution has two parts: 1) Keep the physics step cost as small as possible 2) Stop the debt from growing, by clamping frame time `dt = min(dt, 0.05)`, discarding too big values (e.g. window was dragged) and limiting the amount of steps per frame. The 0.05 -value depends on the application and can be too small or large, but a good balance is to find a value that reflects how slow the game can be and still run at its worst, e.g. 1.0/20.0 = 0.05ms (20fps).

```
steps = 0
accumulator += clamped_dt;                                 // clamp dt to avoid the "spiral of death"
while (accumulator >= fixed_dt && steps <= max_steps) {    // e.g. fixed_dt = 1.0f/60.0f "physics step"
    step(fixed_dt); 
    accumulator -= fixed_dt;
    steps += 1;
}
if (steps >= max_steps) {
    accumulator = 0;
}
```

## LLM Disclosure

LLM's were used as a secondary tool for research, debugging and learning. I worked through each problem step by step, thinking about library API design and trying to understand the underlying math and physics problems.

## Coursework

The coursework can be found under 'submissions'-folder.

### Custom Math Lib

<img width="858" height="953" alt="image" src="https://github.com/user-attachments/assets/383c737f-0e8d-4b5c-904d-09fcb09f6bbb" />
<img width="1038" height="792" alt="image" src="https://github.com/user-attachments/assets/321b6fe5-ec7b-4c34-9038-b9a0fdfe25fe" />

### Separated Axis Theorem

https://github.com/user-attachments/assets/20f1e52e-2bba-4ce6-b58f-64cfb2cb41ed

### Particles
 
https://github.com/user-attachments/assets/91cf4941-7550-48b8-9384-81b86771c790

### Spring Force

https://github.com/user-attachments/assets/29213bb4-51a8-4af3-95c9-3137caa82b3f

### Mass Collision

https://github.com/user-attachments/assets/3a5c8d1e-465f-4dec-b62c-23ebcde6e797

### Physics-based Car Controller

https://github.com/user-attachments/assets/a971fb77-db30-4ae1-bb2c-cb428bd6dead

### Convex Mass Collision Physics

https://github.com/user-attachments/assets/79a836fe-e5f1-42b8-85d4-3c5884e562a0
