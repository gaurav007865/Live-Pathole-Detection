#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/features2d.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <fstream>
#include <sstream>

using namespace cv;
using namespace std;

class PotholeDetector {
private:
    Mat template_img;
    double detection_threshold;
    int min_area;
    int max_area;
    
public:
    PotholeDetector() {
        detection_threshold = 0.7;
        min_area = 100;
        max_area = 10000;
    }
    
    void setDetectionThreshold(double threshold) {
        detection_threshold = threshold;
    }
    
    void setAreaConstraints(int min, int max) {
        min_area = min;
        max_area = max;
    }
    
    // Load template image for template matching
    bool loadTemplate(const string& template_path) {
        template_img = imread(template_path, IMREAD_GRAYSCALE);
        if (template_img.empty()) {
            cout << "Error: Could not load template image" << endl;
            return false;
        }
        return true;
    }
    
    // Detect potholes using multiple methods
    vector<Rect> detectPotholes(const Mat& input_image) {
        vector<Rect> detections;
        
        // Convert to grayscale if needed
        Mat gray;
        if (input_image.channels() == 3) {
            cvtColor(input_image, gray, COLOR_BGR2GRAY);
        } else {
            gray = input_image.clone();
        }
        
        // Method 1: Edge detection and contour analysis
        vector<Rect> edge_detections = detectByEdges(gray);
        detections.insert(detections.end(), edge_detections.begin(), edge_detections.end());
        
        // Method 2: Template matching (if template is loaded)
        if (!template_img.empty()) {
            vector<Rect> template_detections = detectByTemplate(gray);
            detections.insert(detections.end(), template_detections.begin(), template_detections.end());
        }
        
        // Method 3: Blob detection
        vector<Rect> blob_detections = detectByBlobs(gray);
        detections.insert(detections.end(), blob_detections.begin(), blob_detections.end());
        
        // Remove overlapping detections
        return removeOverlappingDetections(detections);
    }
    
private:
    // Detect potholes using edge detection and contour analysis
    vector<Rect> detectByEdges(const Mat& gray) {
        vector<Rect> detections;
        
        // Apply Gaussian blur to reduce noise
        Mat blurred;
        GaussianBlur(gray, blurred, Size(5, 5), 0);
        
        // Edge detection using Canny
        Mat edges;
        Canny(blurred, edges, 50, 150);
        
        // Morphological operations to close gaps
        Mat kernel = getStructuringElement(MORPH_ELLIPSE, Size(3, 3));
        Mat closed;
        morphologyEx(edges, closed, MORPH_CLOSE, kernel);
        
        // Find contours
        vector<vector<Point>> contours;
        findContours(closed, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
        
        // Analyze contours
        for (const auto& contour : contours) {
            double area = contourArea(contour);
            
            // Filter by area
            if (area < min_area || area > max_area) continue;
            
            // Calculate contour properties
            double perimeter = arcLength(contour, true);
            double circularity = 4 * M_PI * area / (perimeter * perimeter);
            
            // Potholes typically have irregular shapes with low circularity
            if (circularity < 0.3 && area > 200) {
                Rect bounding_rect = boundingRect(contour);
                detections.push_back(bounding_rect);
            }
        }
        
        return detections;
    }
    
    // Detect potholes using template matching
    vector<Rect> detectByTemplate(const Mat& gray) {
        vector<Rect> detections;
        
        // Template matching
        Mat result;
        matchTemplate(gray, template_img, result, TM_CCOEFF_NORMED);
        
        // Find locations where template matches
        while (true) {
            double min_val, max_val;
            Point min_loc, max_loc;
            minMaxLoc(result, &min_val, &max_val, &min_loc, &max_loc);
            
            if (max_val < detection_threshold) break;
            
            // Create bounding rectangle
            Rect detection_rect(max_loc.x, max_loc.y, template_img.cols, template_img.rows);
            detections.push_back(detection_rect);
            
            // Mask out this detection to find next best match
            rectangle(result, detection_rect, Scalar(0), -1);
        }
        
        return detections;
    }
    
    // Detect potholes using blob detection
    vector<Rect> detectByBlobs(const Mat& gray) {
        vector<Rect> detections;
        
        // Create blob detector parameters
        SimpleBlobDetector::Params params;
        params.minThreshold = 10;
        params.maxThreshold = 200;
        params.minArea = min_area;
        params.maxArea = max_area;
        params.minCircularity = 0.1;
        params.maxCircularity = 0.8;
        params.minConvexity = 0.5;
        params.minInertiaRatio = 0.1;
        
        // Create blob detector
        Ptr<SimpleBlobDetector> detector = SimpleBlobDetector::create(params);
        
        // Detect blobs
        vector<KeyPoint> keypoints;
        detector->detect(gray, keypoints);
        
        // Convert keypoints to rectangles
        for (const auto& kp : keypoints) {
            int size = kp.size;
            Rect rect(kp.pt.x - size/2, kp.pt.y - size/2, size, size);
            detections.push_back(rect);
        }
        
        return detections;
    }
    
    // Remove overlapping detections
    vector<Rect> removeOverlappingDetections(const vector<Rect>& detections) {
        if (detections.empty()) return detections;
        
        vector<Rect> filtered;
        vector<bool> used(detections.size(), false);
        
        for (size_t i = 0; i < detections.size(); i++) {
            if (used[i]) continue;
            
            Rect current = detections[i];
            used[i] = true;
            filtered.push_back(current);
            
            // Check for overlaps with remaining detections
            for (size_t j = i + 1; j < detections.size(); j++) {
                if (used[j]) continue;
                
                Rect other = detections[j];
                Rect intersection = current & other;
                
                // If overlap is significant, mark as used
                if (intersection.area() > 0.5 * min(current.area(), other.area())) {
                    used[j] = true;
                }
            }
        }
        
        return filtered;
    }
};

// Main function for testing
int main(int argc, char** argv) {
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " <image_path> [template_path]" << endl;
        cout << "Example: " << argv[0] << " road_image.jpg template.jpg" << endl;
        return -1;
    }
    
    string image_path = argv[1];
    string template_path = "";
    
    if (argc > 2) {
        template_path = argv[2];
    }
    
    // Load input image
    Mat input_image = imread(image_path);
    if (input_image.empty()) {
        cout << "Error: Could not load input image: " << image_path << endl;
        return -1;
    }
    
    cout << "Loaded image: " << image_path << endl;
    cout << "Image size: " << input_image.cols << "x" << input_image.rows << endl;
    
    // Create pothole detector
    PotholeDetector detector;
    
    // Load template if provided
    if (!template_path.empty()) {
        if (detector.loadTemplate(template_path)) {
            cout << "Loaded template: " << template_path << endl;
        }
    }
    
    // Set detection parameters
    detector.setDetectionThreshold(0.6);
    detector.setAreaConstraints(100, 5000);
    
    // Detect potholes
    auto start_time = chrono::high_resolution_clock::now();
    
    vector<Rect> detections = detector.detectPotholes(input_image);
    
    auto end_time = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::milliseconds>(end_time - start_time);
    
    cout << "Detection completed in " << duration.count() << " ms" << endl;
    cout << "Found " << detections.size() << " potential potholes" << endl;
    
    // Draw detections on image
    Mat result_image = input_image.clone();
    for (size_t i = 0; i < detections.size(); i++) {
        const Rect& rect = detections[i];
        
        // Draw rectangle around detection
        rectangle(result_image, rect, Scalar(0, 255, 0), 2);
        
        // Add label
        string label = "Pothole " + to_string(i + 1);
        putText(result_image, label, Point(rect.x, rect.y - 10), 
                FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 255, 0), 2);
        
        cout << "Detection " << (i + 1) << ": " << rect << " (Area: " << rect.area() << ")" << endl;
    }
    
    // Save result
    string output_path = "detection_result.jpg";
    imwrite(output_path, result_image);
    cout << "Result saved to: " << output_path << endl;
    
    // Display result (if GUI is available)
    if (getenv("DISPLAY") != nullptr || getenv("WAYLAND_DISPLAY") != nullptr) {
        namedWindow("Pothole Detection Result", WINDOW_AUTOSIZE);
        imshow("Pothole Detection Result", result_image);
        cout << "Press any key to close..." << endl;
        waitKey(0);
        destroyAllWindows();
    }
    
    return 0;
}

// Additional utility functions for integration with web interface

extern "C" {
    // Function to process image data from web interface
    const char* processImageData(const unsigned char* image_data, int width, int height, int channels) {
        try {
            // Create Mat from image data
            Mat image(height, width, CV_8UC3, (void*)image_data);
            
            // Create detector and process
            PotholeDetector detector;
            vector<Rect> detections = detector.detectPotholes(image);
            
            // Convert results to JSON string
            stringstream json;
            json << "{\"detections\":[";
            
            for (size_t i = 0; i < detections.size(); i++) {
                if (i > 0) json << ",";
                json << "{";
                json << "\"x\":" << detections[i].x << ",";
                json << "\"y\":" << detections[i].y << ",";
                json << "\"width\":" << detections[i].width << ",";
                json << "\"height\":" << detections[i].height << ",";
                json << "\"area\":" << detections[i].area();
                json << "}";
            }
            
            json << "],\"count\":" << detections.size() << "}";
            
            // Return JSON string (note: memory management needed in production)
            static string result = json.str();
            return result.c_str();
            
        } catch (const exception& e) {
            static string error = "{\"error\":\"" + string(e.what()) + "\"}";
            return error.c_str();
        }
    }
}
