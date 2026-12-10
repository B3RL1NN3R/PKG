# TransformLab

Qt desktop application for 3D visualization of the Cyrillic letter Р and procedurally generated concave twisted flanges with an offset through-hole.

## Download
Windows version:

[Download TransformLab v1.0.0](https://github.com/B3RL1NN3R/PKG/releases/tag/TransformLab)

## Features

- Switch between the wireframe letter Р and a solid procedural part
- Reproducible Seed-based generation of gear teeth, polygonal holes, offset, twist, taper and thickness
- Indexed homogeneous vertices, CCW triangles, unique edges and optional mesh subdivision
- Euler–Poincaré topology validation, vertex-average center and surface-area diagnostics
- Independent scaling (including mirroring), translation and X/Y/Z rotations
- Arbitrary-axis rotation defined by two points P1 and P2, with a dashed axis and live 4 × 4 model matrix
- Handwritten LookAt and perspective matrices, homogeneous frustum clipping and perspective division
- Orbital camera with mouse control, adjustable azimuth, elevation, height, distance and field of view
- Three synchronized orthographic views on Oxy, Oxz and Oyz with automatic fitting, axes and grid scale
- Back-face culling with mirrored-normal correction
- Software triangle rasterization, Z-buffer and Lambert flat shading with an adjustable point light
- Validated numerical inputs with 0.1 increments, transformation and camera reset controls
