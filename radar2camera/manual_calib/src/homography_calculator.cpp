/*
 * Homography Matrix Calculator
 * Usage: 
 *   ./homography_calculator [image_path] [points_file](optional)
 */
#include <opencv2/opencv.hpp>
#include <iostream>
#include <fstream>
#include <vector>

using namespace cv;
using namespace std;

// 从点对应关系计算单应性矩阵
Mat calculateHomography(const vector<Point2f>& srcPoints, 
                       const vector<Point2f>& dstPoints) {
    if(srcPoints.size() < 4 || dstPoints.size() < 4) {
        cerr << "At least 4 point pairs are required" << endl;
        exit(1);
    }
    
    // 使用RANSAC方法计算单应性矩阵
    Mat H = findHomography(srcPoints, dstPoints, RANSAC);
    return H;
}

// 可视化点对应关系和变换结果
void visualizeHomography(const Mat& image, 
                        const vector<Point2f>& srcPoints,
                        const vector<Point2f>& dstPoints,
                        const Mat& H) {
    Mat warpedImage;
    warpPerspective(image, warpedImage, H, image.size());
    
    // 绘制原始点和变换后的点
    Mat displayImage = image.clone();
    for(size_t i = 0; i < srcPoints.size(); ++i) {
        circle(displayImage, srcPoints[i], 5, Scalar(0, 0, 255), -1); // 红色: 原始点
        circle(warpedImage, dstPoints[i], 5, Scalar(0, 255, 0), -1); // 绿色: 目标点
        line(displayImage, srcPoints[i], dstPoints[i], Scalar(255, 0, 0), 2); // 蓝色连线
    }
    
    // 拼接显示原始图像和变换后图像
    Mat combined;
    hconcat(displayImage, warpedImage, combined);
    
    imshow("Homography Transformation", combined);
    waitKey(0);
}

int main(int argc, char** argv) {
    if(argc < 2) {
        cout << "Usage: " << argv[0] << " <image_path> [points_file]" << endl;
        return 0;
    }
    
    // 读取图像
    Mat image = imread(argv[1]);
    if(image.empty()) {
        cerr << "Could not open or find the image" << endl;
        return -1;
    }
    
    vector<Point2f> srcPoints, dstPoints;
    
    if(argc == 3) {
        // 从文件读取点对
        ifstream file(argv[2]);
        if(!file.is_open()) {
            cerr << "Could not open points file" << endl;
            return -1;
        }
        
        float x1, y1, x2, y2;
        while(file >> x1 >> y1 >> x2 >> y2) {
            srcPoints.emplace_back(x1, y1);
            dstPoints.emplace_back(x2, y2);
        }
    } else {
        // 交互式选择点对
        cout << "Click on the image to select source points (ESC to finish)" << endl;
        
        namedWindow("Select Points");
        setMouseCallback("Select Points", [](int event, int x, int y, int flags, void* userdata) {
            auto* points = static_cast<vector<Point2f>*>(userdata);
            if(event == EVENT_LBUTTONDOWN) {
                points->emplace_back(x, y);
                cout << "Selected point: (" << x << ", " << y << ")" << endl;
            }
        }, &srcPoints);
        
        imshow("Select Points", image);
        waitKey(0);
        destroyWindow("Select Points");
        
        cout << "Now select the corresponding destination points" << endl;
        setMouseCallback("Select Points", [](int event, int x, int y, int flags, void* userdata) {
            auto* points = static_cast<vector<Point2f>*>(userdata);
            if(event == EVENT_LBUTTONDOWN) {
                points->emplace_back(x, y);
                cout << "Selected point: (" << x << ", " << y << ")" << endl;
            }
        }, &dstPoints);
        
        imshow("Select Points", image);
        waitKey(0);
    }
    
    // 计算单应性矩阵
    Mat H = calculateHomography(srcPoints, dstPoints);
    
    cout << "Calculated Homography Matrix:" << endl;
    cout << H << endl;
    
    // 可视化结果
    visualizeHomography(image, srcPoints, dstPoints, H);
    
    return 0;
}
