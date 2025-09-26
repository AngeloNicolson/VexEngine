Cohen-Sutherland Clipping Algorithm

OVERVIEW
The Cohen-Sutherland clipping algorithm is a line clipping algorithm used in computer graphics to determine which parts of a line segment lie within a rectangular clipping window. It was developed by Danny Cohen and Ivan Sutherland.

HOW IT WORKS

Region Codes (Outcodes)
The algorithm divides the 2D plane into 9 regions using 4-bit codes:

1001 | 1000 | 1010
-----+------+-----
0001 | 0000 | 0010  
-----+------+-----
0101 | 0100 | 0110

- Bit 0: Point is to the left of clip window
- Bit 1: Point is to the right of clip window  
- Bit 2: Point is below clip window
- Bit 3: Point is above clip window

Algorithm Steps
1. Compute outcodes for both endpoints of the line segment
2. Trivial acceptance: If both outcodes are 0000, line is completely inside
3. Trivial rejection: If logical AND of outcodes is non-zero, line is completely outside
4. Clipping: Otherwise, clip the line against window boundaries

PSEUDOCODE
function cohenSutherlandClip(x0, y0, x1, y1, xmin, ymin, xmax, ymax):
    outcode0 = computeOutcode(x0, y0, xmin, ymin, xmax, ymax)
    outcode1 = computeOutcode(x1, y1, xmin, ymin, xmax, ymax)
    
    while true:
        if (outcode0 | outcode1) == 0:
            // Trivial acceptance
            return accept line segment
        else if (outcode0 & outcode1) != 0:
            // Trivial rejection  
            return reject line segment
        else:
            // Line needs clipping
            // Pick endpoint outside window
            // Clip against window boundary
            // Update endpoint and outcode

ADVANTAGES
- Simple to understand and implement
- Efficient for cases with many lines outside the window
- Works well when most lines are either completely inside or outside

DISADVANTAGES
- Can be inefficient for lines that cross multiple boundaries
- May require multiple iterations for complex cases
- Not optimal for lines that partially intersect the window

APPLICATIONS
- 2D graphics rendering
- CAD systems
- Geographic information systems (GIS)
- Any system requiring line clipping against rectangular boundaries

REFERENCES
- Cohen, Danny; Sutherland, Ivan (1967). "Line-clipping"
- Foley, James D., et al. "Computer Graphics: Principles and Practice"