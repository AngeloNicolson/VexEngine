#include <iostream>

// Region codes for Cohen-Sutherland clipping
const int INSIDE = 0; // 0000
const int LEFT = 1;   // 0001
const int RIGHT = 2;  // 0010
const int BOTTOM = 4; // 0100
const int TOP = 8;    // 1000

// Compute the bit code for a point (x, y) using the clip rectangle
int computeOutCode(double x, double y, double xmin, double ymin, double xmax, double ymax) {
    int code = INSIDE;          // initialised as being inside of clip window
    
    if (x < xmin)           // to the left of clip window
        code |= LEFT;
    else if (x > xmax)      // to the right of clip window
        code |= RIGHT;
    if (y < ymin)           // below the clip window
        code |= BOTTOM;
    else if (y > ymax)      // above the clip window
        code |= TOP;
        
    return code;
}

// Cohen-Sutherland clipping algorithm clips a line from
// P0 = (x0, y0) to P1 = (x1, y1) against a rectangle with 
// diagonal from (xmin, ymin) to (xmax, ymax).
bool cohenSutherlandClip(double& x0, double& y0, double& x1, double& y1,
                        double xmin, double ymin, double xmax, double ymax) {
    // Compute outcodes for P0, P1, and whatever point lies outside the clip rectangle
    int outcode0 = computeOutCode(x0, y0, xmin, ymin, xmax, ymax);
    int outcode1 = computeOutCode(x1, y1, xmin, ymin, xmax, ymax);
    bool accept = false;

    while (true) {
        if (!(outcode0 | outcode1)) {
            // Bitwise OR is 0: both points inside window; trivially accept and exit loop
            accept = true;
            break;
        } else if (outcode0 & outcode1) {
            // Bitwise AND is not 0: both points share an outside zone (LEFT, RIGHT, TOP, or BOTTOM)
            // so both must be outside window; exit loop (accept is false)
            break;
        } else {
            // Failed both tests, so calculate the line segment to clip
            // from an outside point to an intersection with clip edge
            double x, y;

            // At least one endpoint is outside the clip rectangle; pick it.
            int outcodeOut = outcode1 > outcode0 ? outcode1 : outcode0;

            // Now find the intersection point;
            // use formulas:
            //   slope = (y1 - y0) / (x1 - x0)
            //   x = x0 + (1 / slope) * (ym - y0), where ym is ymin or ymax
            //   y = y0 + slope * (xm - x0), where xm is xmin or xmax
            // No need to worry about divide-by-zero because, in each case, the
            // outcode bit being tested guarantees the denominator is non-zero
            if (outcodeOut & TOP) {           // point is above the clip window
                x = x0 + (x1 - x0) * (ymax - y0) / (y1 - y0);
                y = ymax;
            } else if (outcodeOut & BOTTOM) { // point is below the clip window
                x = x0 + (x1 - x0) * (ymin - y0) / (y1 - y0);
                y = ymin;
            } else if (outcodeOut & RIGHT) {  // point is to the right of clip window
                y = y0 + (y1 - y0) * (xmax - x0) / (x1 - x0);
                x = xmax;
            } else if (outcodeOut & LEFT) {   // point is to the left of clip window
                y = y0 + (y1 - y0) * (xmin - x0) / (x1 - x0);
                x = xmin;
            }

            // Now we move outside point to intersection point to clip
            // and get ready for next pass.
            if (outcodeOut == outcode0) {
                x0 = x;
                y0 = y;
                outcode0 = computeOutCode(x0, y0, xmin, ymin, xmax, ymax);
            } else {
                x1 = x;
                y1 = y;
                outcode1 = computeOutCode(x1, y1, xmin, ymin, xmax, ymax);
            }
        }
    }
    return accept;
}

// Example usage
int main() {
    // Define clipping window
    double xmin = 10, ymin = 10, xmax = 100, ymax = 100;
    
    // Test line segment
    double x0 = 5, y0 = 5, x1 = 120, y1 = 120;
    
    std::cout << "Original line: (" << x0 << ", " << y0 << ") to (" << x1 << ", " << y1 << ")" << std::endl;
    
    if (cohenSutherlandClip(x0, y0, x1, y1, xmin, ymin, xmax, ymax)) {
        std::cout << "Clipped line: (" << x0 << ", " << y0 << ") to (" << x1 << ", " << y1 << ")" << std::endl;
    } else {
        std::cout << "Line is completely outside the clipping window." << std::endl;
    }
    
    return 0;
}