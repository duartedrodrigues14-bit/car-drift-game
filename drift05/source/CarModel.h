#pragma once
#include <string>
#include <vector>

class CarModel {
public:
    CarModel();
    ~CarModel();
    bool loadOBJ(const std::string& objPath, const std::string& mtlPath);
    void draw() const;
    // Draw the four independently animated wheel assemblies around their pivots.
    void drawWheels(float steeringDegrees, float frontCamberDegrees,
                    float rearCamberDegrees, float frontYOffset,
                    float rearYOffset, float spinDegrees) const;
    bool hasSeparatedWheels() const { return wheelPartCount > 0; }
    bool isLoaded() const { return loaded; }
private:
    struct Part { unsigned int displayList; float color[3]; };
    struct WheelPart { unsigned int displayList; float color[3]; int wheel; };
    std::vector<Part> parts;
    std::vector<WheelPart> wheelParts;
    int wheelPartCount;
    bool loaded;
};
