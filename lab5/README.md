# ClippingLab

Qt desktop application for clipping line segments and polygons using geometric clipping algorithms and spatial indexing.

## Download
Windows version:

[Download ClippingLab v1.0.0](https://github.com/B3RL1NN3R/PKG/releases/tag/ClippingLab)

## Features

- Line clipping using the Liang–Barsky algorithm
- Convex polygon clipping using the Sutherland–Hodgman algorithm
- Complex polygon clipping using a modified Weiler–Atherton algorithm with support for concave polygons, holes, self-intersections and disconnected regions
- Bitmask-based AABB pre-filtering and Quadtree spatial indexing
- File-based input and interactive clipping window and polygon configuration
- Coordinate grid with interactive zooming and panning
- Robust geometric comparisons using an epsilon of 10⁻⁷ and handling of degenerate cases
- Real-time clipping of 500,000 line segments with an animated clipping window and FPS monitoring
- Performance benchmarking: Liang–Barsky vs. Cohen–Sutherland, arithmetic operation counts and Quadtree depth and density analysis
- Dedicated benchmark window with seven performance charts
