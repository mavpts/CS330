How do I approach designing software?
I start by figuring out the smallest working version first. I look at what parts need to talk to each other, like files, textures, cameras, and shaders, and I sketch out the layout before writing a ton of code. If something is already built in a starter template, I try to understand it instead of ripping it all out.

What new design skills has your work on the project helped you to craft?
This project helped me get better at planning around real limits, like how flat shapes and curved shapes meet in a 3D scene. I also got better at thinking about visual state, such as making sure texture settings and camera modes do not mess up the next object that gets drawn.

What design process did you follow for your project work?
I started with a real object I 3D printed, which gave me a clear target for the chessboard and pawns. Then I broke the scene into layers: background, board squares, pawn parts, textures, lighting, and camera controls. When one piece did not fit right, I adjusted the sizes, overlaps, or scaling until the whole scene looked right.

How could tactics from your design approach be applied in future work?
Breaking a big system into small, testable layers works anywhere. In my job as a field technician, or when I mess with my homelab, I check things layer by layer. I already check power, connections, and config one layer at a time. Planning defaults and safe fallbacks saves hours of guessing later.

How do I approach developing programs?
I like to get the code to compile and run early, even if it looks ugly. After that, I change one thing at a time and read the actual error messages instead of guessing. I also keep backups or notes of what changed so I can roll back fast.

What new development strategies did you use while working on your 3D scene?
I used loops to place the chessboard squares and build repeating parts instead of copy-pasting dozens of blocks by hand. I also added a key-press guard for the `M` toggle so tapping once switches between orthographic and perspective view without flickering. Checking file paths and matching header declarations to `.cpp` files became a big habit too.

How did iteration factor into your development?
Iteration was basically the whole project. My first versions had missing texture declarations, weird seams on the pawn, stretched patterns, and a phantom light when I zeroed out a light source. Each pass fixed one problem and usually revealed the next one.

How has your approach to developing code evolved throughout the milestones, which led you to the project’s completion?
Early on, I treated each week like a separate assignment. Once the later milestones stacked on top of earlier code, I had to protect my interfaces, keep variable names straight, and test after every edit. By the end, I spent less time rewriting everything and more time isolating exact bugs.

How can computer science help me in reaching my goals?
Computer science gives me a stronger mental model for how software, networks, and hardware fail. Even if I am not writing OpenGL code every day, it helps me move toward systems engineering, virtualization, infrastructure work, and finishing my degree at SNHU.

How do computational graphics and visualizations give you new knowledge and skills that can be applied in your future educational pathway?
Upper-level classes get way easier when you can picture math instead of just memorizing formulas. Matrices, coordinate spaces, lighting angles, and debugging shader states train your brain to trace problems across multiple layers at once.

How do computational graphics and visualizations give you new knowledge and skills that can be applied in your future professional pathway?
Visualizing data and system states is huge in IT and operations. Whether I am reading logs, mapping out VLANs, or explaining a hardware issue to a teammate, knowing how to turn messy numbers into a clear picture makes troubleshooting faster.
