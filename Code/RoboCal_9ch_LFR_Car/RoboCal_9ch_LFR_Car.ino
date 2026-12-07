// ================================================================
//  RoboCal_9ch_LFR_Car.ino  (Bluetooth SPP version, 9-sensor white-LED array)
//
//  ESP32 Line Following Robot
//  Features:
//    - ROBOCal 9-sensor array (white LED emitters + red-LED receivers)
//    - Same sketch is also the Bluetooth RC car (DRIVE command) - one firmware, both modes
//    - PD control with auto-inverted colour detection
//    - Junction handling: T, Cross, 45°, Inward-45°, Dotted
//    - Geometry-based lookahead (robot dimensions encoded)
//    - Path memory stack with NVS persistence
//    - Bluetooth Classic (SPP) text-command interface for tuning/monitoring
//
//  All global variable DEFINITIONS are here.
//  All other files contain only extern declarations.
//
//  --------------------------------------------------------------
//  BLUETOOTH COMMAND PROTOCOL (plain text, one command per line,
//  terminated with '\n'). Pair with the ESP32 first (default name
//  "LFR_Robot", no PIN or PIN 1234 depending on board), then open
//  any serial-over-Bluetooth terminal app and send these lines:
//
//    START                 -> begin line following
//    STOP                  -> stop motors, halt line following
//    CAL                   -> run sensor calibration (~1.8s, blocking)
//    SET kp=50 kd=500 sp=180   -> update PID / base speed (any subset)
//    SENSORS               -> one-shot JSON: {"raw":[...],"on":[...]}
//    THRESH                 -> human-readable threshold dump
//    STATUS                -> JSON: inverted/junction/path/path_depth
//    CLEARPATH             -> wipe remembered path
//    HELP                  -> list commands
//
//    -- Added for the Bluetooth app --
//    CONFIG                 -> JSON: sensor_count / mode / drive_active
//    MODE AUTO|MANUAL        -> switch junction-decision mode
//    SETPATH LRSU...         -> load a manual turn sequence (MANUAL mode)
//    CLEARMANUAL             -> wipe the manual turn sequence
//    DRIVE l=<-255..255> r=<-255..255>  -> live RC drive (Bluetooth Car).
//                               Auto-stops if not repeated within 400ms.
//
//  Every command gets a reply terminated with '\n' so a terminal
//  app or your own app can treat this like a simple request/response
//  line protocol (no WiFi, no internet check, no HTTP required).
// ================================================================

#include "Globals.h"
#include "Robot_Config.h"
#include "Sensors.h"
#include "Motor_driver.h"
#include "ManualMode.h"
#include "Calibration.h"
#include "PathMemory.h"
#include "Junction.h"

#include <BluetoothSerial.h>
#include <Preferences.h>

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth Classic is not enabled! Use Tools > Board > "ESP32 Dev Module" (not ESP32-S3/C3).
#endif

// ================================================================
//  GLOBAL DEFINITIONS  (one definition per variable, here only)
// ================================================================

Preferences   preferences;
BluetoothSerial SerialBT;

bool  robot_running = false;
bool  inverted      = false;

// PID params (BT-tunable)
float kp         = 50.0f;
float kd         = 500.0f;
int   base_speed = 180;

// Sensor state
int     sensor_min[SENSOR_COUNT]  = {0};
int     sensor_max[SENSOR_COUNT]  = {4095};
int     threshold[SENSOR_COUNT]   = {2000};
int     s[SENSOR_COUNT]           = {0};
int     sensor_position           = 0;
int     total                     = 0;
float   avg                       = SET_POINT;
uint8_t sensor_pattern            = 0;

// ================================================================
//  BLUETOOTH NAME
// ================================================================
const char* bt_device_name = "LFR_Robot_Mohsin";

// ================================================================
//  COMMAND HANDLERS  (mirror of the old HTTP handlers)
// ================================================================

void bt_println(const String &s) {
  SerialBT.println(s);
}

void cmd_start() {
  robot_running = true;
  bt_println("OK START");
}

void cmd_stop() {
  robot_running = false;
  motor(0, 0);
  bt_println("OK STOP");
}

// Bug fix #1 + #6 carried over: runs calibration, THEN replies
void cmd_calibrate() {
  robot_running = false;
  motor(0, 0);
  calibrate_sensors();          // blocking ~1.8s
  bt_println("OK CAL");
}

// SET kp=50 kd=500 sp=180  (any subset, any order, space separated)
void cmd_set(const String &args) {
  int start = 0;
  while (start < (int)args.length()) {
    int sp = args.indexOf(' ', start);
    if (sp == -1) sp = args.length();
    String token = args.substring(start, sp);
    token.trim();
    int eq = token.indexOf('=');
    if (eq != -1) {
      String key = token.substring(0, eq);
      String val = token.substring(eq + 1);
      key.trim();
      val.trim();
      if (key == "kp")      kp = val.toFloat();
      else if (key == "kd") kd = val.toFloat();
      else if (key == "sp") base_speed = val.toInt();
    }
    start = sp + 1;
  }
  save_calibration();
  bt_println("OK SET kp=" + String(kp) + " kd=" + String(kd) + " sp=" + String(base_speed));
}

void cmd_sensors() {
  int raw[SENSOR_COUNT];
  for (int i = 0; i < SENSOR_COUNT; i++) raw[i] = analogRead(sensor_pins[i]);

  String j = "{\"raw\":[";
  for (int i = 0; i < SENSOR_COUNT; i++) {
    j += raw[i];
    if (i < SENSOR_COUNT - 1) j += ",";
  }
  j += "],\"on\":[";
  for (int i = 0; i < SENSOR_COUNT; i++) {
    j += s[i];
    if (i < SENSOR_COUNT - 1) j += ",";
  }
  j += "]}";
  bt_println(j);
}

void cmd_thresholds() {
  String d = "";
  for (int i = 0; i < SENSOR_COUNT; i++) {
    d += "S" + String(i + 1) + ": " + threshold[i];
    d += " [" + String(sensor_min[i]) + "-" + String(sensor_max[i]) + "]";
    if (i < SENSOR_COUNT - 1) d += " | ";
  }
  bt_println(d);
}

void cmd_status() {
  String j = "{";
  j += "\"inverted\":"   + String(inverted ? "true" : "false") + ",";
  j += "\"junction\":\"" + String(junction_name(last_junction)) + "\",";
  j += "\"path\":\""     + path_to_string() + "\",";
  j += "\"path_depth\":" + String(path_depth);
  j += "}";
  bt_println(j);
}

void cmd_clearpath() {
  path_clear();
  path_save();
  bt_println("OK CLEARPATH");
}

// EMIT 0|1 : switch the array emitters (L pin) off/on - extra, not used by the app
void cmd_emit(const String &args) {
  String a = args; a.trim();
  digitalWrite(EMITTER_PIN, (a == "0") ? LOW : HIGH);
  bt_println(String("OK EMIT ") + (a == "0" ? "0" : "1"));
}

void cmd_help() {
  bt_println("Commands: START STOP CAL SET kp=.. kd=.. sp=.. SENSORS THRESH STATUS CLEARPATH "
             "CONFIG MODE AUTO|MANUAL SETPATH LRSU.. CLEARMANUAL DRIVE l=.. r=.. EMIT 0|1 HELP");
}

// -------- CONFIG: lets the app auto-adapt its UI to this firmware build --------
void cmd_config() {
  String j = "{";
  j += "\"sensor_count\":" + String(SENSOR_COUNT) + ",";
  j += "\"mode\":\""       + String(manual_mode ? "MANUAL" : "AUTO") + "\",";
  j += "\"running\":"      + String(robot_running ? "true" : "false") + ",";
  j += "\"drive_active\":" + String(drive_active ? "true" : "false") + ",";
  j += "\"manual_path\":\"" + manual_path_to_string() + "\"";
  j += "}";
  bt_println(j);
}

// -------- MODE AUTO | MANUAL --------
void cmd_mode(const String &args) {
  String a = args;
  a.trim();
  a.toUpperCase();
  if (a == "MANUAL") {
    manual_mode = true;
    robot_running = false;
    motor(0, 0);
    bt_println("OK MODE MANUAL");
  } else if (a == "AUTO") {
    manual_mode = false;
    robot_running = false;
    motor(0, 0);
    bt_println("OK MODE AUTO");
  } else {
    bt_println("ERR MODE expects AUTO or MANUAL");
  }
}

// -------- SETPATH LRSU... (Manual mode turn programming) --------
void cmd_setpath(const String &args) {
  manual_set_path(args);
  bt_println("OK SETPATH " + manual_path_to_string());
}

void cmd_clearmanual() {
  manual_clear_path();
  bt_println("OK CLEARMANUAL");
}

// -------- DRIVE l=<pwm> r=<pwm>  (Bluetooth Car / live RC control) --------
void cmd_drive(const String &args) {
  int l = 0, r = 0;
  int start = 0;
  while (start < (int)args.length()) {
    int sp = args.indexOf(' ', start);
    if (sp == -1) sp = args.length();
    String token = args.substring(start, sp);
    token.trim();
    int eq = token.indexOf('=');
    if (eq != -1) {
      String key = token.substring(0, eq);
      String val = token.substring(eq + 1);
      key.trim();
      val.trim();
      if (key == "l") l = val.toInt();
      else if (key == "r") r = val.toInt();
    }
    start = sp + 1;
  }
  // RC driving overrides autonomous line following
  robot_running = false;
  manual_drive(l, r);
  bt_println("OK DRIVE");
}

// ================================================================
//  COMMAND DISPATCH
// ================================================================
void handle_line(String line) {
  line.trim();
  if (line.length() == 0) return;

  String cmd = line;
  String args = "";
  int sp = line.indexOf(' ');
  if (sp != -1) {
    cmd  = line.substring(0, sp);
    args = line.substring(sp + 1);
  }
  cmd.toUpperCase();

  if      (cmd == "START")     cmd_start();
  else if (cmd == "STOP")      cmd_stop();
  else if (cmd == "CAL")       cmd_calibrate();
  else if (cmd == "SET")       cmd_set(args);
  else if (cmd == "SENSORS")   cmd_sensors();
  else if (cmd == "THRESH")    cmd_thresholds();
  else if (cmd == "STATUS")    cmd_status();
  else if (cmd == "CLEARPATH") cmd_clearpath();
  else if (cmd == "CONFIG")     cmd_config();
  else if (cmd == "MODE")       cmd_mode(args);
  else if (cmd == "SETPATH")    cmd_setpath(args);
  else if (cmd == "CLEARMANUAL") cmd_clearmanual();
  else if (cmd == "DRIVE")      cmd_drive(args);
  else if (cmd == "EMIT")      cmd_emit(args);
  else if (cmd == "HELP")      cmd_help();
  else bt_println("ERR unknown command: " + cmd);
}

// ================================================================
//  SETUP
// ================================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== LFR Boot (Bluetooth build) ===");

  motor_setup();
  sensors_setup();
  load_calibration();
  path_load();

  SerialBT.begin(bt_device_name);   // classic SPP, discoverable as "LFR_Robot"
  Serial.println("Bluetooth SPP started, pair with: " + String(bt_device_name));

  bt_println("READY " + String(bt_device_name) + " (send HELP for commands)");
}

// ================================================================
//  LOOP
// ================================================================
String bt_buffer = "";

void loop() {
  // Non-blocking line reassembly from Bluetooth
  while (SerialBT.available()) {
    char c = (char)SerialBT.read();
    if (c == '\n' || c == '\r') {
      if (bt_buffer.length() > 0) {
        handle_line(bt_buffer);
        bt_buffer = "";
      }
    } else {
      bt_buffer += c;
      if (bt_buffer.length() > 120) bt_buffer = ""; // guard against garbage
    }
  }

  // Fail-safe: stop the car if the phone stops sending DRIVE commands
  // (works whether or not the line-follower is running)
  manual_drive_watchdog();

  if (!robot_running) return;

  // Junction pipeline: reads sensors, classifies pattern, handles
  // junction if detected. Returns true if junction was handled
  // (skip PID this cycle since motors were already moved).
  bool junction_handled = junction_pipeline();

  if (!junction_handled) {
    // Normal line following
    PID_LINE_FOLLOW();
  }
}
