//
// The contents of this file are subject to the Mozilla Public License
// Version 1.0 (the "License"); you may not use this file except in
// compliance with the License. You may obtain a copy of the License
// at http://www.mozilla.org/MPL/
// 
// Software distributed under the License is distributed on an "AS IS"
// basis, WITHOUT WARRANTY OF ANY KIND, either express or implied. See
// the License for the specific language governing rights and
// limitations under the License.
//
// This software was developed as part of the legOS project.
//
// Contributor: Pat Welch (legOS@mousebrains.com)

#ifndef _TouchSensor_H_
#define _TouchSensor_H_

#include <c++/Sensor.H>

// This is class deals with touch sensors, which are in passive mode.
// See Sensor for all methods

// Identical to Sensor, so by using #define instead of derived class,
// it saves ~48 bytes of code

#define TouchSensor Sensor	

// class TouchSensor : public Sensor {
// public:
// TouchSensor(const Sensor::Port port) : Sensor(port, false) {}
// };

#endif // _TouchSensor_H_
