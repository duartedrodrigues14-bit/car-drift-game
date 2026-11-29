#include "Vehicle.h"
#include <algorithm>
#include <cmath>

static constexpr float PI = 3.1415926535f;
static float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
static float wrapAngle(float a) {
    while (a > PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

Vehicle::Vehicle() { reset(); }

void Vehicle::reset() {
    s = VehicleState{};
    s.x = 0.0f; s.z = 0.0f; s.heading = 0.0f; s.gear = 1;
    s.rpm = 900.0f; s.combo = 1.0f;
    vx = vy = steerFiltered = driftChain = 0.0f;
    upLatch = downLatch = false;
}

float Vehicle::engineTorque(float rpm) const {
    // Smooth naturally aspirated-style torque curve; later replaced by engine configs.
    const float peak = 420.0f;
    const float rise = clampf((rpm - 700.0f) / 3000.0f, 0.0f, 1.0f);
    const float fall = clampf((7800.0f - rpm) / 2500.0f, 0.12f, 1.0f);
    return peak * (0.62f + 0.38f * rise) * fall;
}

void Vehicle::update(const VehicleInput& in, float dt, float roadGrade, float roadOffset) {
    dt = clampf(dt, 0.001f, 0.033f);
    const float throttle = clampf(in.throttle, 0.0f, 1.0f);
    const float brake = clampf(in.brake, 0.0f, 1.0f);

    if (in.shiftUp && !upLatch && s.gear < 6) s.gear++;
    if (in.shiftDown && !downLatch && s.gear > 1) s.gear--;
    upLatch = in.shiftUp;
    downLatch = in.shiftDown;

    // Steering becomes progressively less sensitive at speed, with gentle self-centering.
    const float speed = std::fabs(vx);
    const float steerLimit = 0.62f / (1.0f + speed * 0.018f);
    const float targetSteer = in.steer * steerLimit;
    steerFiltered += (targetSteer - steerFiltered) * clampf(dt * 8.0f, 0.0f, 1.0f);
    s.steerAngle = steerFiltered;

    const float wheelRadius = 0.33f;
    const float finalDrive = 3.90f;
    const float wheelRpm = speed / (2.0f * PI * wheelRadius) * 60.0f;
    const float coupledRpm = wheelRpm * ratios[static_cast<size_t>(s.gear - 1)] * finalDrive;
    s.rpm = clampf(900.0f + throttle * 250.0f + coupledRpm, 900.0f, 7800.0f);

    const float mass = 1320.0f;
    const float engineForce = engineTorque(s.rpm) * ratios[static_cast<size_t>(s.gear - 1)]
                            * finalDrive * 0.88f / wheelRadius;
    float drive = throttle * engineForce;
    const float offRoad = std::fabs(roadOffset) > 4.8f ? clampf((std::fabs(roadOffset)-4.8f)/7.0f,0.0f,1.0f) : 0.0f;
    drive *= (1.0f - offRoad*0.58f);
    // A small traction limit gives controllable wheelspin instead of instant full grip.
    // Alignment has a small handling effect; the visual setup is shown in the garage.
    const float rearCamberQuality = clampf(1.0f - std::fabs(tuning.rearCamberDeg + 1.5f) * 0.025f, 0.78f, 1.0f);
    const float rearGrip = (in.handbrake ? 0.30f : (0.91f - 0.30f * throttle)) * rearCamberQuality;
    const float maxDrive = mass * 9.81f * 0.56f * rearGrip;
    drive = clampf(drive, -maxDrive, maxDrive);

    const float brakeForce = brake * mass * 9.81f * 0.82f;
    if (speed > 0.2f) {
        const float sign = (vx > 0.0f) ? 1.0f : -1.0f;
        drive -= sign * brakeForce;
    } else {
        vx = 0.0f;
    }

    // Longitudinal resistance and engine braking when off throttle.
    const float rolling = 110.0f + speed * 5.0f + speed * speed * 0.42f;
    const float engineBrake = (throttle < 0.03f) ? 170.0f : 0.0f;
    float ax = drive / mass - (vx == 0.0f ? 0.0f : (rolling + engineBrake + offRoad*900.0f) / mass * (vx > 0 ? 1.0f : -1.0f));
    // Gravity acts along the road: uphill slows the car, downhill helps it accelerate.
    ax += -9.81f * clampf(roadGrade,-0.28f,0.28f);

    // Bicycle-model yaw response with rear slip allowed to build gradually.
    const float wheelbase = 2.55f;
    const float safeSpeed = std::max(2.0f, std::fabs(vx));
    const float desiredYaw = (vx >= 0.0f ? 1.0f : -1.0f) * (speed / wheelbase) * std::tan(steerFiltered);
    const float lateralDemand = std::fabs(desiredYaw) * safeSpeed;
    const float frontCamberQuality = clampf(1.0f - std::fabs(tuning.frontCamberDeg + 2.0f) * 0.025f, 0.78f, 1.0f);
    const float frontLimit = 7.6f * frontCamberQuality * (1.0f-offRoad*0.52f);
    const float rearBaseLimit = in.handbrake ? 2.2f : (5.9f - throttle * 1.0f);
    const float rearLimit = rearBaseLimit * (1.0f - 0.35f * clampf(std::fabs(vy) / 9.0f, 0.0f, 1.0f)) * (1.0f-offRoad*0.58f);
    const float frontInfluence = clampf(frontLimit / std::max(frontLimit, lateralDemand), 0.25f, 1.0f);
    const float rearInfluence = clampf(rearLimit / std::max(rearLimit, lateralDemand), 0.18f, 1.0f);
    const float yawTarget = desiredYaw * (0.58f * frontInfluence + 0.42f * rearInfluence);
    const float yawResponse = in.handbrake ? 3.0f : 5.2f;
    s.yawRate += (yawTarget - s.yawRate) * clampf(dt * yawResponse, 0.0f, 1.0f);

    // Lateral velocity decays with grip, but rear grip reduces under throttle/handbrake.
    const float lateralGrip = in.handbrake ? 0.48f : (0.90f - throttle * 0.18f);
    const float lateralTarget = -s.yawRate * 0.72f + steerFiltered * speed * 0.23f;
    vy += (lateralTarget - vy) * clampf(dt * (2.0f + lateralGrip * 5.0f), 0.0f, 1.0f);
    vy = clampf(vy, -15.0f, 15.0f);

    vx += ax * dt;
    vx = clampf(vx, -12.0f, 58.0f);
    if (std::fabs(vx) < 0.08f && throttle < 0.05f) vx = 0.0f;

    s.heading = wrapAngle(s.heading + s.yawRate * dt);
    const float cs = std::cos(s.heading), sn = std::sin(s.heading);
    // Local forward is +Z (the Silvia model faces +Z); local right is +X.
    const float worldVx = vx * sn + vy * cs;
    const float worldVz = vx * cs - vy * sn;
    s.x += worldVx * dt;
    s.z += worldVz * dt;

    const float velocityAngle = std::atan2(vy, std::max(0.1f, std::fabs(vx)));
    s.driftAngle = velocityAngle * 180.0f / PI;
    s.speedKmh = std::sqrt(vx * vx + vy * vy) * 3.6f;
    s.drifting = (speed > 7.0f && std::fabs(s.driftAngle) > 9.0f);

    // Lightweight visual suspension model. It reacts to longitudinal and lateral
    // acceleration, then damps toward rest so the body does not jitter.
    const float longitudinalG = clampf(ax / 9.81f, -1.2f, 1.2f);
    const float lateralAccel = clampf((s.yawRate * vx) / 9.81f, -1.2f, 1.2f);
    const float frontTarget = clampf(-longitudinalG * 0.030f, -0.035f, 0.035f);
    const float rearTarget  = clampf(longitudinalG * 0.030f, -0.035f, 0.035f);
    const float suspensionBlend = clampf(dt * 7.5f, 0.0f, 1.0f);
    s.frontSuspension += (frontTarget - s.frontSuspension) * suspensionBlend;
    s.rearSuspension  += (rearTarget - s.rearSuspension) * suspensionBlend;
    const float pitchTarget = clampf(longitudinalG * 2.8f, -3.2f, 3.2f);
    const float rollTarget = clampf(-lateralAccel * 2.2f, -3.5f, 3.5f);
    s.bodyPitchDeg += (pitchTarget - s.bodyPitchDeg) * clampf(dt * 5.0f, 0.0f, 1.0f);
    s.bodyRollDeg += (rollTarget - s.bodyRollDeg) * clampf(dt * 6.0f, 0.0f, 1.0f);

    if (s.drifting && throttle > 0.12f && brake < 0.75f) {
        const float angleQuality = clampf(1.0f - std::fabs(std::fabs(s.driftAngle) - 25.0f) / 35.0f, 0.15f, 1.0f);
        const float speedFactor = clampf(speed / 18.0f, 0.35f, 2.0f);
        const float smoothness = clampf(1.0f - std::fabs(in.steer) * 0.10f, 0.55f, 1.0f);
        s.score += dt * 120.0f * angleQuality * speedFactor * smoothness;
        driftChain += dt;
        s.combo = clampf(1.0f + driftChain * 0.20f, 1.0f, 4.0f);
    } else {
        driftChain = std::max(0.0f, driftChain - dt * 2.2f);
        s.combo = clampf(1.0f + driftChain * 0.20f, 1.0f, 4.0f);
    }
}
