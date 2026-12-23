#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <AssetIO.h>

#include "GamePad.h"

JavaVM* AndroidGamepad::Vm;
jclass AndroidGamepad::VibrationClass;
jmethodID AndroidGamepad::VibrateMethodId;
const float AndroidGamepad::DEADZONE = 0.12f;
AndroidGamepad* AndroidGamepad::s_Players[4] = { nullptr, nullptr, nullptr, nullptr };

AndroidGamepad::AndroidGamepad() {
    m_playerIndex = -1;
    m_deviceId = -1;
    /*m_pCurrButtonStates = m_buttonStates[0];
    m_pPrevButtonStates = m_buttonStates[1];

    memset(m_pCurrButtonStates, false, 21);
    memset(m_pPrevButtonStates, false, 21);*/
    m_pCurrButtonStates = m_buttonStates[0];
    m_pPrevButtonStates = m_buttonStates[1];

    for (int i = 0; i < 21; ++i) {
        m_pCurrButtonStates[i].store(false, std::memory_order_relaxed);
        m_pPrevButtonStates[i].store(false, std::memory_order_relaxed);
        m_pressedLatch[i].store(false, std::memory_order_relaxed);
        m_framePressed[i] = false;
    }

    m_connected = false;
    m_leftStickX = 0.0f;
    m_leftStickY = 0.0f;
    m_rightStickX = 0.0f;
    m_rightStickY = 0.0f;
    m_leftTrigger = 0.0f;
    m_rightTrigger = 0.0f;
    m_layoutType = GamepadLayout::STANDARD;
}

void AndroidGamepad::update(){
    /*bool* pTempGamePadStates = m_pPrevButtonStates;
    m_pPrevButtonStates = m_pCurrButtonStates;
    m_pCurrButtonStates = pTempGamePadStates;
    memcpy(m_pCurrButtonStates, m_pPrevButtonStates, 21);
    for (size_t i = 0; i < MAX_BUTTONS; ++i) {
        m_currDown[i] = m_rawDown[i].load(std::memory_order_relaxed);

        // exchange(false) liest den Latch aus UND setzt ihn in einem Schritt wieder auf false
        m_framePressed[i] = m_pressedLatch[i].exchange(false, std::memory_order_relaxed);
    }
    std::atomic<bool>* pTempGamePadStates = m_pPrevButtonStates;
    m_pPrevButtonStates = m_pCurrButtonStates;
    m_pCurrButtonStates = pTempGamePadStates;

    for (int i = 0; i < 21; ++i) {
        bool curr = m_pPrevButtonStates[i].load(std::memory_order_relaxed);
        m_pCurrButtonStates[i].store(curr, std::memory_order_relaxed);
    }*/

    std::atomic<bool>* pTempGamePadStates = m_pPrevButtonStates;
    m_pPrevButtonStates = m_pCurrButtonStates;
    m_pCurrButtonStates = pTempGamePadStates;

    for (int i = 0; i < 21; ++i) {
        bool curr = m_pPrevButtonStates[i].load(std::memory_order_relaxed);
        m_pCurrButtonStates[i].store(curr, std::memory_order_relaxed);
        m_framePressed[i] = m_pressedLatch[i].exchange(false, std::memory_order_relaxed);
    }
}

void AndroidGamepad::setVibration(float leftMotor, float rightMotor) {
    if (m_deviceId == -1 || Vm == nullptr || VibrateMethodId == nullptr) return;

    JNIEnv* env = nullptr;
    bool isAttached = false;
    int res = Vm->GetEnv((void**)&env, JNI_VERSION_1_6);

    if (res == JNI_EDETACHED) {
        if (Vm->AttachCurrentThread(&env, nullptr) == 0) {
         isAttached = true;
        }
    }

    if (env != nullptr) {
        env->CallStaticVoidMethod(VibrationClass, VibrateMethodId, m_deviceId, leftMotor, rightMotor);
        if (isAttached) {
            Vm->DetachCurrentThread();
        }
    }
}

float AndroidGamepad::getLeftStickX() const  {
    return m_leftStickX;
}

float AndroidGamepad::getLeftStickY() const  {
    return m_leftStickY;
}

float AndroidGamepad::getRightStickX() const  {
    return m_rightStickX;
}

float AndroidGamepad::getRightStickY() const {
    return m_rightStickY;
}

float AndroidGamepad::getLeftTrigger() const  {
    return m_leftTrigger;
}

float AndroidGamepad::getRightTrigger() const {
    return m_rightTrigger;
}

bool AndroidGamepad::buttonPressed(GamepadButton button) const {
    if (button < 0 || button >= 21) return false;

    bool edgeDetected = m_pCurrButtonStates[button].load(std::memory_order_relaxed) &&
                        !m_pPrevButtonStates[button].load(std::memory_order_relaxed);

    return m_framePressed[button] || edgeDetected;
}

bool AndroidGamepad::buttonDown(GamepadButton button) const {
    //if (button < 0 || button >= MAX_BUTTONS) return false;
    //return m_currDown[button];
    if (button < 0 || button >= 21) return false;
    return m_pCurrButtonStates[button].load(std::memory_order_relaxed);
}

bool AndroidGamepad::buttonUp(GamepadButton button) const {
    return !m_pCurrButtonStates[button] && m_pPrevButtonStates[button];
}

bool AndroidGamepad::isConnected() {
    return m_connected;
}

int AndroidGamepad::getDeviceId() const {
    return m_deviceId;
}

GamepadLayout AndroidGamepad::getLayoutType() const{
    return  m_layoutType;
}

void AndroidGamepad::setLeftStickX(float leftStickX){
    m_leftStickX = leftStickX;
}

void AndroidGamepad::setLeftStickY(float leftStickY){
    m_leftStickY = leftStickY;
}

void AndroidGamepad::setRightStickX(float rightStickX){
    m_rightStickX = rightStickX;
}

void AndroidGamepad::setRightStickY(float rightStickY){
    m_rightStickY = rightStickY;
}

void AndroidGamepad::setLeftTrigger(float leftTrigger){
    m_leftTrigger = leftTrigger;
}

void AndroidGamepad::setRightTrigger(float rightTrigger){
    m_rightTrigger = rightTrigger;
}

void AndroidGamepad::setConnected(bool connected){
    m_connected = connected;
}

void AndroidGamepad::setLayoutType(GamepadLayout layoutType){
    m_layoutType = layoutType;
}

void AndroidGamepad::setDeviceId(int deviceId){
    m_deviceId = deviceId;
}

void AndroidGamepad::setButtonState(GamepadButton button, bool isPressed) {
    //m_pCurrButtonStates[button] = isPressed;
    if (button < 0 || button >= 21) return;

    // Setzt den aktuellen Zustand und gibt den vorherigen atomar zurück
    bool wasDown = m_pCurrButtonStates[button].exchange(isPressed, std::memory_order_relaxed);

    // Wenn der Button gerade neu gedrückt wurde, im Latch merken
    if (isPressed && !wasDown) {
        m_pressedLatch[button].store(true, std::memory_order_relaxed);
    }
}

void AndroidGamepad::reset() {
    m_deviceId = -1;
    m_connected = false;
    memset(m_pCurrButtonStates, false, 21);
    memset(m_pPrevButtonStates, false, 21);
    m_leftStickX = m_leftStickY = m_rightStickX = m_rightStickY = 0.0f;
    m_leftTrigger = m_rightTrigger = 0.0f;
}

IGamePad* AndroidGamepad::GetPlayer(int playerIndex) {
    if (playerIndex >= 0 && playerIndex < 4) {
        return AndroidGamepad::s_Players[playerIndex];
    }
    return nullptr;
}

IGamePad* AndroidGamepad::GetPlayer(){
    for (int i = 0; i < 4; ++i) {
        if (AndroidGamepad::s_Players[i]->isConnected()) {
            return AndroidGamepad::s_Players[i];
        }
    }
    return nullptr;
}

void AndroidGamepad::Update() {
    for (int i = 0; i < 4; ++i) {
        IGamePad* player = AndroidGamepad::GetPlayer(i);
        if (player) {
            player->update();
        }
    }
}

void AndroidGamepad::Initialize(JNIEnv* env)  {
    for (int i = 0; i < 4; ++i) {
        AndroidGamepad::s_Players[i] = new AndroidGamepad();
        AndroidGamepad::s_Players[i]->m_playerIndex = i;
    }

    env->GetJavaVM(&Vm);
    jclass localClass = env->FindClass("com/android/webgpu/GamepadManager");
    VibrationClass = (jclass)env->NewGlobalRef(localClass);
    VibrateMethodId = env->GetStaticMethodID(VibrationClass, "callVibration", "(IFF)V");
}

void AndroidGamepad::Shutdown() {
    for (auto & s_Player : s_Players) {
        if (s_Player) {
            delete s_Player;
            s_Player = nullptr;
        }
    }
}

GamepadButton AndroidGamepad::MapKeyCode(int32_t keyCode) {
    //if(m_layoutType == GamepadLayout::STANDARD){
        switch (keyCode) {
            case AKEYCODE_BUTTON_A:      return GamepadButton::GAMEPAD_A;
            case AKEYCODE_BUTTON_B:      return GamepadButton::GAMEPAD_B;
            case AKEYCODE_BUTTON_X:      return GamepadButton::GAMEPAD_X;
            case AKEYCODE_BUTTON_Y:      return GamepadButton::GAMEPAD_Y;
            case AKEYCODE_BUTTON_L1:     return GamepadButton::GAMEPAD_LEFT_SHOULDER;
            case AKEYCODE_BUTTON_R1:     return GamepadButton::GAMEPAD_RIGHT_SHOULDER;
            case AKEYCODE_BUTTON_THUMBL: return GamepadButton::GAMEPAD_LEFT_THUMB;
            case AKEYCODE_BUTTON_THUMBR: return GamepadButton::GAMEPAD_RIGHT_THUMB;
            case AKEYCODE_BUTTON_START:  return GamepadButton::GAMEPAD_START;
            case AKEYCODE_BUTTON_SELECT: return GamepadButton::GAMEPAD_BACK;
            case AKEYCODE_DPAD_UP:       return GamepadButton::DPAD_UP;
            case AKEYCODE_DPAD_DOWN:     return GamepadButton::DPAD_DOWN;
            case AKEYCODE_DPAD_LEFT:     return GamepadButton::DPAD_LEFT;
            case AKEYCODE_DPAD_RIGHT:    return GamepadButton::DPAD_RIGHT;
            case AKEYCODE_BUTTON_L2:    return GamepadButton::GAMEPAD_LEFT_TRIGGER;
            case AKEYCODE_BUTTON_R2:    return GamepadButton::GAMEPAD_RIGHT_TRIGGER;
            default:  return GamepadButton::NONE;
        }
    /*}else{
        switch (keyCode) {
            case AKEYCODE_BUTTON_A:      return GamepadButton::GAMEPAD_X;
            case AKEYCODE_BUTTON_B:      return GamepadButton::GAMEPAD_A;
            case AKEYCODE_BUTTON_C:      return GamepadButton::GAMEPAD_B;
            case AKEYCODE_BUTTON_X:      return GamepadButton::GAMEPAD_Y;

            case AKEYCODE_BUTTON_Y:      return GamepadButton::GAMEPAD_LEFT_SHOULDER;
            case AKEYCODE_BUTTON_Z:    return GamepadButton::GAMEPAD_RIGHT_SHOULDER;

            case AKEYCODE_DPAD_UP:       return GamepadButton::DPAD_UP;
            case AKEYCODE_DPAD_DOWN:     return GamepadButton::DPAD_DOWN;
            case AKEYCODE_DPAD_LEFT:     return GamepadButton::DPAD_LEFT;
            case AKEYCODE_DPAD_RIGHT:    return GamepadButton::DPAD_RIGHT;
            case AKEYCODE_BUTTON_L1:    return GamepadButton::GAMEPAD_LEFT_TRIGGER;
            case AKEYCODE_BUTTON_R1:    return GamepadButton::GAMEPAD_RIGHT_TRIGGER;


            case AKEYCODE_BUTTON_START: return GamepadButton::GAMEPAD_RIGHT_THUMB;
            case AKEYCODE_BUTTON_SELECT: return GamepadButton::GAMEPAD_LEFT_THUMB;
            case AKEYCODE_BUTTON_R2:  return GamepadButton::GAMEPAD_START;
            case AKEYCODE_BUTTON_L2: return GamepadButton::GAMEPAD_BACK;

            default:  return GamepadButton::NONE;
        }
    }*/
}

void  AndroidGamepad::ApplyRadialDeadzone(float rawX, float rawY, float& outX, float& outY) {
    float magnitude = std::sqrt(rawX * rawX + rawY * rawY);
    if (magnitude > DEADZONE) {
        if (magnitude > 1.0f) magnitude = 1.0f;

        float normX = rawX / magnitude;
        float normY = rawY / magnitude;
        float normalizedMagnitude = (magnitude - DEADZONE) / (1.0f - DEADZONE);

        outX = normX * normalizedMagnitude;
        outY = normY * normalizedMagnitude;
    } else {
        outX = 0.0f;
        outY = 0.0f;
    }
}