# AutoCore — Milestone 6
## Lab 06.01: Diagnostic Protocol Architecture

### 1. Objective
Design an educational, UDS-inspired diagnostic protocol
for the AutoCore virtual automotive ECU using Classic CAN.

This project implements a simplified subset and does not
claim full ISO 14229 compliance.

### 2. Communication Architecture

Diagnostic Tester
       |
       | CAN Request: 0x600
       v
AutoCore Diagnostic Service Layer
       |
       | Reads or updates existing ECU modules
       v
Fault Manager / Fault History / ECU State / Sensor Data
       |
       | CAN Response: 0x608
       v
Diagnostic Tester

### 3. CAN Configuration

- CAN type: Classic CAN
- Identifier format: Standard 11-bit
- Request identifier: 0x600
- Response identifier: 0x608
- Maximum payload: 8 bytes

### 4. Diagnostic Services

| SID  | Service |
|------|---------|
| 0x22 | Read Data By Identifier |
| 0x19 | Read DTC Information |
| 0x14 | Clear Diagnostic Information |

### 5. Project-Defined Data Identifiers

| DID    | Description |
|--------|-------------|
| 0x0101 | Engine temperature |
| 0x0102 | Vehicle speed |
| 0x0103 | ECU state |
| 0xF190 | ECU identification |

### 6. Negative Response Codes

| NRC  | Description |
|------|-------------|
| 0x11 | Service not supported |
| 0x12 | Sub-function not supported |
| 0x13 | Incorrect message length or invalid format |
| 0x22 | Conditions not correct |
| 0x31 | Request out of range |

Negative response format:

7F <Request SID> <NRC>

Positive response SID:

Request SID + 0x40

### 7. DTC Management Policy

- Active faults are managed by fault_manager.
- Historical diagnostic codes are stored in fault_history.
- A clear-DTC request clears active fault records.
- Historical records are preserved.
- Fault occurrence counts are preserved.
- Fault clearing uses fault_manager_clear().

### 8. Existing Module Reuse

- can_message: CAN message structure and validation
- can_bus: Virtual CAN FIFO
- fault_manager: Active fault records
- fault_history: Historical diagnostic codes
- ecu_state: Current ECU state
- sensor_types: Temperature and speed data

### 9. Implementation Plan

06.01 Diagnostic Protocol Architecture
06.02 Diagnostic Request Parser
06.03 ECU Information and Live Data
06.04 DTC Read Service
06.05 DTC Clear Service
06.06 Negative Response and Error Handling
06.07 Diagnostic Communication Integration
06.08 ARM, QEMU and GDB Validation

### 10. Validation Scope

All initial validation will use software tests and virtual
CAN communication. Physical CAN hardware validation is
outside the scope of this milestone.
