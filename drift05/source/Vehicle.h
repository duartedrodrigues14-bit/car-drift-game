#pragma once
#include <array>

struct VehicleInput {
    float throttle = 0.0f;   // 0..1
    float brake = 0.0f;      // 0..1
    float steer = 0.0f;      // -1..1
    bool handbrake = false;
    bool shiftUp = false;
    bool shiftDown = false;
};

struct VehicleTuning {
    float frontRideHeightMm = 90.0f; // relative setup range, not absolute ground clearance
    float rearRideHeightMm = 100.0f;
    float frontCamberDeg = -2.0f;
    float rearCamberDeg = -1.5f;
};

struct VehicleState {
    float x = 0.0f, z = 0.0f;
    float heading = 0.0f;
    float speedKmh = 0.0f;
    float yawRate = 0.0f;
    float driftAngle = 0.0f;
    float rpm = 900.0f;
    float steerAngle = 0.0f;
    int gear = 1;
    float score = 0.0f;
    float combo = 1.0f;
    bool drifting = false;
    // Visual suspension response: axle compression in metres and body attitude in degrees.
    float frontSuspension = 0.0f;
    float rearSuspension = 0.0f;
    float bodyPitchDeg = 0.0f;
    float bodyRollDeg = 0.0f;
};

class Vehicle {
public:
    Vehicle();
    void reset();
    void update(const VehicleInput& in, float dt, float roadGrade = 0.0f, float roadOffset = 0.0f);
    void setTuning(const VehicleTuning& value) { tuning = value; }
    const VehicleTuning& getTuning() const { return tuning; }
    const VehicleState& state() const { return s; }
private:
    VehicleState s;
    VehicleTuning tuning;
    float vx = 0.0f; // longitudinal velocity in vehicle frame, m/s
    float vy = 0.0f; // lateral velocity in vehicle frame, m/s
    float steerFiltered = 0.0f;
    float driftChain = 0.0f;
    bool upLatch = false, downLatch = false;
    const std::array<float, 6> ratios{{3.20f, 2.10f, 1.50f, 1.18f, 0.96f, 0.80f}};
    float engineTorque(float rpm) const;
};
