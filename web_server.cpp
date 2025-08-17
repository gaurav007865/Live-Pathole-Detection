#include <httplib.h>
#include <opencv2/opencv.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <chrono>

using namespace httplib;
using namespace cv;
using namespace std;

class PotholeWebServer {
private:
    Server server;
    PotholeDetector detector;
    
public:
    PotholeWebServer() {
        setupRoutes();
    }
    
    void setupRoutes() {
        // Serve static files
        server.set_mount_point("/", "./");
        
        // API endpoint for pothole detection
        server.Post("/api/detect", [this](const Request& req, Response& res) {
            handleDetectionRequest(req, res);
        });
        
        // Health check endpoint
        server.Get("/api/health", [](const Request& req, Response& res) {
            res.set_content("{\"status\":\"healthy\"}", "application/json");
        });
        
        // Get detection statistics
        server.Get("/api/stats", [this](const Request& req, Response& res) {
            handleStatsRequest(req, res);
        });
        
        // Error handler
        server.set_error_handler([](const auto& req, auto& res) {
            res.set_content("{\"error\":\"Not found\"}", "application/json");
        });
    }
    
    void handleDetectionRequest(const Request& req, Response& res) {
        try {
            // Check if request has image data
            if (!req.has_file("image")) {
                res.status = 400;
                res.set_content("{\"error\":\"No image provided\"}", "application/json");
                return;
            }
            
            // Get image file from request
            const auto& file = req.get_file_value("image");
            
            // Convert file data to OpenCV Mat
            vector<uchar> image_data(file.content.begin(), file.content.end());
            Mat image = imdecode(image_data, IMREAD_COLOR);
            
            if (image.empty()) {
                res.status = 400;
                res.set_content("{\"error\":\"Invalid image data\"}", "application/json");
                return;
            }
            
            // Get sensitivity parameter
            double sensitivity = 0.7; // default
            if (req.has_param("sensitivity")) {
                sensitivity = stod(req.get_param_value("sensitivity")) / 100.0;
            }
            
            // Set detection parameters
            detector.setDetectionThreshold(sensitivity);
            
            // Process image for pothole detection
            auto start_time = chrono::high_resolution_clock::now();
            vector<Rect> detections = detector.detectPotholes(image);
            auto end_time = chrono::high_resolution_clock::now();
            
            auto processing_time = chrono::duration_cast<chrono::milliseconds>(end_time - start_time);
            
            // Create response JSON
            stringstream json;
            json << "{";
            json << "\"success\":true,";
            json << "\"detections\":[";
            
            for (size_t i = 0; i < detections.size(); i++) {
                if (i > 0) json << ",";
                json << "{";
                json << "\"id\":" << (i + 1) << ",";
                json << "\"x\":" << detections[i].x << ",";
                json << "\"y\":" << detections[i].y << ",";
                json << "\"width\":" << detections[i].width << ",";
                json << "\"height\":" << detections[i].height << ",";
                json << "\"area\":" << detections[i].area();
                json << "}";
            }
            
            json << "],";
            json << "\"count\":" << detections.size() << ",";
            json << "\"processing_time\":" << processing_time.count() << ",";
            json << "\"confidence\":" << (detections.empty() ? 0 : 85) << ",";
            json << "\"image_size\":{";
            json << "\"width\":" << image.cols << ",";
            json << "\"height\":" << image.rows;
            json << "}";
            json << "}";
            
            res.set_content(json.str(), "application/json");
            
        } catch (const exception& e) {
            res.status = 500;
            string error_json = "{\"error\":\"" + string(e.what()) + "\"}";
            res.set_content(error_json, "application/json");
        }
    }
    
    void handleStatsRequest(const Request& req, Response& res) {
        // Return basic statistics
        string stats_json = R"({
            "total_detections": 0,
            "average_confidence": 0,
            "total_processing_time": 0,
            "system_status": "running"
        })";
        
        res.set_content(stats_json, "application/json");
    }
    
    void run(int port = 8080) {
        cout << "Starting Pothole Detection Web Server on port " << port << endl;
        cout << "Open http://localhost:" << port << " in your browser" << endl;
        
        if (!server.listen("0.0.0.0", port)) {
            cerr << "Failed to start server on port " << port << endl;
            return;
        }
        
        cout << "Server started successfully!" << endl;
    }
};

int main(int argc, char** argv) {
    int port = 8080;
    
    if (argc > 1) {
        port = stoi(argv[1]);
    }
    
    try {
        PotholeWebServer server;
        server.run(port);
    } catch (const exception& e) {
        cerr << "Server error: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}

// Include the PotholeDetector class (same as in pothole_detector.cpp)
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
    
    vector<Rect> detectPotholes(const Mat& input_image) {
        vector<Rect> detections;
        
        // Convert to grayscale if needed
        Mat gray;
        if (input_image.channels() == 3) {
            cvtColor(input_image, gray, COLOR_BGR2GRAY);
        } else {
            gray = input_image.clone();
        }
        
        // Edge detection and contour analysis
        vector<Rect> edge_detections = detectByEdges(gray);
        detections.insert(detections.end(), edge_detections.begin(), edge_detections.end());
        
        // Blob detection
        vector<Rect> blob_detections = detectByBlobs(gray);
        detections.insert(detections.end(), blob_detections.begin(), blob_detections.end());
        
        // Remove overlapping detections
        return removeOverlappingDetections(detections);
    }
    
private:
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
