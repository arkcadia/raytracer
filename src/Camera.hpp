#pragma once

#include "Vector.hpp"
#include "commons.hpp"

namespace camera {

class Camera {
public:
    int image_width_  = -1;
    int image_height_ = -1;
    double aspect_ratio_ = -1;

    double   fov_     = 90;
    Vector3f lookfrom_ = Vector3f(0, 0, 0);
    Vector3f lookat_   = Vector3f(0, 0, 0);

    Vector3f pixel00_loc_;
    Vector3f   pixel_delta_u_;
    Vector3f   pixel_delta_v_;

    Vector3f center_;               // Camera center
private:
    Vector3f vup      = Vector3f(0, 1, 0);
    double defocus_angle = 0;  // Variation angle of rays through each pixel
    double focus_dist = 10;    // Distance from camera lookfrom point to plane of perfect focus
    int    samples_per_pixel = 10;   // Count of random samples for each pixel
    int    max_depth         = 10;   // Maximum number of ray bounces into scene
    double pixel_samples_scale;  // Color scale factor for a sum of pixel samples
    Vector3f   u, v, w;              // Camera frame basis vectors
    Vector3f   defocus_disk_u;       // Defocus disk horizontal radius
    Vector3f   defocus_disk_v;       // Defocus disk vertical radius

public:
    void initialize() {
        if (aspect_ratio_ == -1)
            aspect_ratio_ = 1;

        if (image_width_ == -1)
            image_width_ = 800;

        if (image_height_ == -1) {
            image_height_ = image_width_ / aspect_ratio_;
            image_height_ = (image_height_ < 1) ? 1 : image_height_;
        }

        pixel_samples_scale = 1.0 / samples_per_pixel;

        center_ = lookfrom_;

        focus_dist = (lookfrom_ - lookat_).length();

        auto theta = degrees_to_radians(fov_);
        auto h = std::tan(theta/2);
        auto viewport_height = 2 * h * focus_dist;
        auto viewport_width = viewport_height * (double(image_width_)/image_height_);

        // Calculate the u,v,w unit basis vectors for the camera coordinate frame.
        w = unit_vector(lookfrom_ - lookat_);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        // Calculate the vectors across the horizontal and down the vertical viewport edges.
        Vector3f viewport_u = viewport_width * u;    // Vector across viewport horizontal edge
        Vector3f viewport_v = viewport_height * -v;  // Vector down viewport vertical edge

        // Calculate the horizontal and vertical delta vectors to the next pixel.
        pixel_delta_u_ = viewport_u / image_width_;
        pixel_delta_v_ = viewport_v / image_height_;

        // Calculate the location of the upper left pixel.
        auto viewport_upper_left = center_ - (focus_dist * w) - viewport_u/2 - viewport_v/2;
        pixel00_loc_ = viewport_upper_left + 0.5 * (pixel_delta_u_ + pixel_delta_v_);

        // Calculate the camera defocus disk basis vectors.
        auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }
};

} // namespace camera
