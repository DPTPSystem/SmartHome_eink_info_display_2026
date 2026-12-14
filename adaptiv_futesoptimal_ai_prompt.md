# HEATING OPTIMIZER — AI IMPLEMENTATION SPECIFICATION

## STM32F072CB / Embedded C / STM32 HAL

## Specification version: 1.0

---

# 0. COPILOT EXECUTION PROTOCOL

\<execution_protocol>

&#x20; \<role>
&#x20;   You are a senior embedded systems engineer specializing in STM32 microcontrollers, thermal systems, control algorithms and resource-constrained C firmware.
&#x20; \</role>

&#x20; \<mission>
&#x20;   Analyze and eventually implement an adaptive, manufacturer-independent heat-pump heating optimization module inside the existing firmware.
&#x20; \</mission>

\<critical_instruction priority="ABSOLUTE">
The first task is SPECIFICATION ANALYSIS ONLY.

```
DO NOT write code.
DO NOT modify files.
DO NOT create new source files.
DO NOT modify existing firmware.
DO NOT start implementation.

Read and understand this entire specification first.

After analysis, produce a structured technical interpretation and wait for explicit user approval before implementation.
```

\</critical_instruction>

\<analysis_deliverables>
1\. Summarize the intended system architecture.
2\. Identify all algorithm inputs and outputs.
3\. Explain the proposed optimization logic.
4\. Explain the defrost detection strategy.
5\. Identify required internal states and stored variables.
6\. Identify the required timing and data-processing mechanisms.
7\. Identify integration points in the existing firmware.
8\. Identify ambiguities, missing information and technical risks.
9\. Explain how the implementation will remain compatible with the existing firmware.
10\. Present a proposed implementation plan.
\</analysis_deliverables>

\<approval_gate>
Stop after presenting the analysis.
Wait for explicit approval from the user.
Only then begin implementation.
\</approval_gate>

\</execution_protocol>

# 1. SYSTEM OBJECTIVE

\<system_definition>

\<name>Adaptive Heating Optimizer\</name>

\<primary_objective>
Determine the lowest practical heat-pump supply-water temperature that maintains the desired indoor comfort level.
\</primary_objective>

\<secondary_objectives>
\- Learn the thermal response of the building.
\- Learn the relationship between supply-water temperature and indoor temperature.
\- Evaluate heat-exchanger operating conditions.
\- Detect abnormal operating periods.
\- Improve recommendations using historical observations.
\- Avoid unnecessary supply-temperature changes.
\- Minimize energy consumption indirectly by reducing the required supply-water temperature.
\</secondary_objectives>

\<operating_mode>
RECOMMENDATION_ONLY
\</operating_mode>

\<actuator_control>
DISABLED
\</actuator_control>

\<manufacturer_dependency>
NONE
\</manufacturer_dependency>

\<important_limitation>
The optimizer does not measure electrical power, water flow rate or mass flow rate.

```
Therefore, it MUST NOT claim to calculate actual thermal power, electrical efficiency or COP.

Temperature measurements may only be used to estimate thermal conditions and identify trends.
```

\</important_limitation>

\</system_definition>

# 2. TARGET HARDWARE AND SOFTWARE

```yaml
hardware:
  microcontroller: STM32F072CB

software:
  language: C
  hardware_abstraction: STM32 HAL
  integration: existing_firmware

resource_constraints:
  dynamic_memory_allocation: forbidden
  floating_point: avoid_when_possible
  fixed_point_arithmetic: preferred
  integer_arithmetic: preferred
  computational_complexity: low
  memory_usage: low
  deterministic_execution: required
  blocking_delays: forbidden

architecture:
  hardware_access_from_optimizer: forbidden
  direct_heat_pump_control: forbidden
  independent_sensor_drivers: forbidden
  independent_scheduler: avoid
```

The existing firmware is the source of truth for sensor acquisition, scheduling, storage and user-interface integration.

Do not introduce duplicate implementations of existing functionality.

# 3. INPUT SENSOR DEFINITIONS

## 3.1 Initial sensor configuration

The initial implementation MUST use exactly five temperature inputs.

```yaml
sensors:
  DS1:
    type: DS18B20
    location: secondary_heat_exchanger_inlet
    meaning: heating_circuit_supply_temperature

  DS2:
    type: DS18B20
    location: primary_heat_exchanger_inlet
    meaning: heat_pump_supply_side_temperature

  DS3:
    type: DS18B20
    location: secondary_heat_exchanger_outlet
    meaning: heating_circuit_return_temperature

  DS4:
    type: DS18B20
    location: primary_heat_exchanger_outlet
    meaning: primary_circuit_return_temperature

  INDOOR:
    type: AM2320
    location: main_living_area
    meaning: representative_indoor_air_temperature
```

## 3.2 Sensor interpretation

```text
DS1 = Secondary supply temperature
DS2 = Primary supply temperature
DS3 = Secondary return temperature
DS4 = Primary return temperature
INDOOR = Indoor air temperature
```

IMPORTANT:

DS2 represents the measured heat-pump supply-side temperature.

During normal heating operation, it is expected to reflect the configured heat-pump supply target reasonably well.

However, it is a measured temperature, not a direct digital reading of the heat-pump setpoint.

The optimizer MUST distinguish between:

- measured supply temperature;
- inferred stable operating/setpoint level;
- transient temperature changes.

A short-term DS2 variation MUST NOT automatically be interpreted as a manual setpoint change.

## 3.3 Future expansion

Future sensors may include:

```yaml
future_inputs:
  - additional_DS18B20_floor_pipe_sensors
  - outdoor_temperature
```

These inputs are NOT available to the initial implementation.

The architecture SHOULD support their later integration without redesigning the optimization core.

# 4. TEMPERATURE DERIVATIONS

Calculate the following values from the filtered sensor measurements:

```text
PRIMARY_DELTA = DS2 - DS4

SECONDARY_DELTA = DS1 - DS3

HOT_SIDE_APPROACH = DS2 - DS1

COLD_SIDE_APPROACH = DS4 - DS3
```

These values describe the temperature relationships across the heat exchanger.

They MUST be evaluated over time rather than interpreted from a single measurement.

Requirements:

- Detect abnormal values.
- Detect sudden changes.
- Detect persistent changes.
- Detect possible deterioration of heat-transfer conditions.
- Avoid conclusions based on insufficient data.

Do not convert these temperature differences into thermal power or COP.

# 5. CONFIGURATION PARAMETERS

All important parameters MUST be centrally configurable.

```yaml
configuration:

  indoor_target:
    default_celsius: 22
    user_adjustable: true

  comfort:
    lower_offset_celsius: -1
    upper_offset_celsius: +1

  supply_recommendation:
    minimum_celsius: 25
    maximum_celsius: 45
    resolution_celsius: 1

  recommendation:
    maximum_frequency: once_per_day
    generate_only_when_justified: true
    manual_execution_required: true

  optimization:
    objective: lowest_supply_temperature_while_maintaining_comfort
    use_historical_data: true
    use_temperature_trends: true
    use_hysteresis: true
    use_building_thermal_response: true

  safety:
    reject_invalid_sensor_data: true
    exclude_defrost_periods: true
    suppress_uncertain_recommendations: true
```

Do not scatter configuration values throughout the implementation.

If additional thresholds are required, propose them during specification analysis.

Do not silently invent system-specific thermal parameters.

# 6. ALGORITHM ARCHITECTURE

The optimizer SHOULD consist of logically separated processing stages.

```text
SENSOR INPUT
     |
     v
INPUT VALIDATION
     |
     v
TEMPERATURE FILTERING
     |
     v
DEFROST DETECTION
     |
     v
HEAT EXCHANGER ANALYSIS
     |
     v
INDOOR TEMPERATURE TREND ANALYSIS
     |
     v
BUILDING RESPONSE MODEL
     |
     v
OPTIMIZATION DECISION
     |
     v
SAFETY VALIDATION
     |
     v
RECOMMENDATION OUTPUT
```

Each stage MUST have a clearly defined responsibility.

The architecture SHOULD allow individual stages to be tested independently.

# 7. SENSOR PROCESSING

\<sensor_processing>

&#x20; \<requirements>     - Process sensor measurements periodically.     - Validate all incoming values.     - Reject invalid or stale measurements.     - Filter short-term measurement noise.     - Preserve meaningful long-term temperature trends.     - Avoid excessive RAM usage.   \</requirements>

&#x20; \<filtering>     Use a simple moving average or another computationally inexpensive filter.

```
Prefer fixed-size buffers or incremental averaging.

Do not use dynamically allocated buffers.

Filtering parameters MUST be configurable.
```

&#x20; \</filtering>

\<data_quality>
Each processing interval MUST have a data-quality status.

```
Invalid data MUST NOT contribute to:
- thermal trend calculations;
- building response learning;
- optimization decisions.
```

\</data_quality>

\</sensor_processing>

# 8. DEFROST DETECTION

\<defrost_detection>

&#x20; \<problem>
&#x20;   No direct heat-pump defrost status signal is currently available.
&#x20; \</problem>

&#x20; \<input>
&#x20;   DS1, DS2, DS3, DS4
&#x20; \</input>

\<detection_strategy>
Detect defrost-like behavior using temperature patterns and their rates of change.
\</detection_strategy>

\<possible_indicators>
\- Sudden decrease in primary-side temperatures.
\- Abnormal changes in primary temperature differences.
\- Sudden changes in primary-to-secondary temperature relationships.
\- A temporary operating pattern inconsistent with normal heating.
\</possible_indicators>

\<required_behavior>
When defrost is detected or strongly suspected:

```
- Mark the interval as DEFROST or TRANSITION.
- Exclude the interval from normal trend calculations.
- Exclude the interval from learning.
- Do not generate a supply-temperature increase recommendation.
- Wait for stable normal operation before resuming optimization.
```

\</required_behavior>

\<uncertainty_policy>
False-negative defrost detection could corrupt the learning model.

```
Therefore, uncertain intervals SHOULD be excluded from learning rather than treated as normal operation.
```

\</uncertainty_policy>

&#x20; \<implementation>
&#x20;   Use a lightweight state machine with configurable detection thresholds and recovery conditions.

```
Avoid overly complex pattern recognition.
```

&#x20; \</implementation>

\</defrost_detection>

# 9. INDOOR TEMPERATURE TREND ANALYSIS

\<indoor_analysis>

&#x20; \<input>
&#x20;   Filtered AM2320 indoor temperature.
&#x20; \</input>

\<required_metrics>
\- Current filtered indoor temperature.
\- Difference from configured target temperature.
\- Long-term temperature trend.
\- Temperature change rate.
\- Time spent inside the comfort range.
\- Persistent heating or cooling behavior.
\</required_metrics>

\<trend_estimation>
Use at least two different observation windows or an equivalent low-cost method.

```
The short-term window helps identify recent changes.

The long-term window determines whether a change is persistent.
```

\</trend_estimation>

\<thermal_inertia>
The building contains underfloor heating and has significant thermal inertia.

```
The algorithm MUST account for delayed indoor temperature response.

Short-term indoor fluctuations MUST NOT trigger immediate optimization decisions.
```

\</thermal_inertia>

\<comfort_interpretation>
Target temperature = user-configured value.

```
Comfort range = target temperature +/- 1 Celsius degree.

Stable operation inside the comfort range should normally result in no recommendation.
```

\</comfort_interpretation>

\</indoor_analysis>

# 10. BUILDING RESPONSE LEARNING

\<learning_model>

&#x20; \<objective>
&#x20;   Learn how the building responds to changes in heat-pump supply temperature.
&#x20; \</objective>

\<learned_relationships>
\- Supply temperature versus indoor temperature.
\- Supply temperature versus indoor temperature trend.
\- Time delay between supply-temperature changes and indoor response.
\- Stable operating conditions.
\- Historical results of previous recommendations.
\</learned_relationships>

\<manual_setpoint_changes>
The user manually changes the heat-pump setting.

```
The optimizer has no direct access to the actual setpoint.

Detect a possible new operating level by observing a persistent change in DS2.

Do not interpret short-term fluctuations as a new setting.

Associate subsequent valid indoor temperature observations with the new inferred operating level.
```

\</manual_setpoint_changes>

\<learning_constraints>
\- Use simple adaptive statistics or lightweight rule-based learning.
\- No machine learning framework.
\- No neural networks.
\- No model predictive control.
\- No dynamic memory allocation.
\- Persist useful learned data if existing storage mechanisms allow it.
\- Recover learned data after firmware restart when persistence is implemented.
\</learning_constraints>

&#x20; \<confidence>
&#x20;   The model MUST maintain an indication of learning confidence or data sufficiency.

```
Limited historical data MUST result in conservative recommendations.
```

&#x20; \</confidence>

\</learning_model>

# 11. OPTIMIZATION DECISION ENGINE

\<optimization_engine>

&#x20; \<objective>
&#x20;   Find the lowest practical supply temperature that maintains indoor comfort.
&#x20; \</objective>

\<decision_inputs>
\- Filtered indoor temperature.
\- Indoor temperature trend.
\- Configured indoor target.
\- Inferred current supply operating level.
\- Heat exchanger temperature differences.
\- Defrost status.
\- Sensor data quality.
\- Historical building response.
\- Learning confidence.
\</decision_inputs>

\<decision_rules>

```
<rule id="R01">
  CONDITION:
  Indoor temperature is persistently below target and its long-term trend is decreasing.

  ACTION:
  Evaluate whether increasing supply temperature is necessary.
</rule>

<rule id="R02">
  CONDITION:
  Indoor temperature is stable within the comfort range.

  ACTION:
  Normally maintain the current operating recommendation.
</rule>

<rule id="R03">
  CONDITION:
  Indoor temperature is persistently above target and its long-term trend is increasing.

  ACTION:
  Evaluate whether reducing supply temperature is possible.
</rule>

<rule id="R04">
  CONDITION:
  Indoor temperature is inside the comfort range but is slowly approaching one of its boundaries.

  ACTION:
  Evaluate the trend and historical thermal response before deciding.
</rule>

<rule id="R05">
  CONDITION:
  Heat exchanger measurements indicate abnormal or unstable operation.

  ACTION:
  Reduce confidence in the optimization decision or suppress the recommendation.
</rule>

<rule id="R06">
  CONDITION:
  Defrost, transition, sensor failure or insufficient data is detected.

  ACTION:
  Do not generate a new optimization recommendation.
</rule>
```

\</decision_rules>

\<decision_quality>
Use hysteresis and observation periods to avoid oscillation.

```
Do not react to individual measurements.

Historical response MUST influence the recommendation.

The algorithm MUST distinguish between:
- insufficient heating capacity;
- temporary temperature disturbances;
- abnormal heat exchanger behavior;
- normal building thermal inertia;
- genuine opportunity to reduce supply temperature.
```

\</decision_quality>

\<output_constraints>
Minimum recommended supply temperature: 25 Celsius degrees.

```
Maximum recommended supply temperature: 45 Celsius degrees.

Recommendation resolution: 1 Celsius degree.

Recommendations MUST be expressed as integer Celsius values.
```

\</output_constraints>

\</optimization_engine>

# 12. RECOMMENDATION SCHEDULER

\<recommendation_scheduler>

\<processing_frequency>
Sensor processing and optimization decisions MUST be separate operations.
\</processing_frequency>

\<sensor_processing>
Run periodically using the existing firmware scheduler.
\</sensor_processing>

&#x20; \<optimization>
&#x20;   Evaluate the system over longer observation periods.

```
Generate a recommendation at most once per day.

A new recommendation is not mandatory every day.
```

&#x20; \</optimization>

\<conditions_for_recommendation>
\- Sufficient valid historical data.
\- No active defrost or transition condition.
\- Adequate data quality.
\- Meaningful optimization opportunity.
\- No recent recommendation within the restriction period.
\</conditions_for_recommendation>

\<non_blocking>
Do not introduce blocking delays.

```
Do not interfere with other firmware tasks.
```

\</non_blocking>

\</recommendation_scheduler>

# 13. OUTPUT DATA MODEL

The optimization module MUST provide a structured result.

Proposed logical structure:

```c
typedef struct
{
    uint8_t recommendation_available;

    int16_t current_supply_temperature;
    int16_t recommended_supply_temperature;

    int16_t indoor_temperature;
    int16_t indoor_target_temperature;

    int16_t indoor_temperature_error;

    int16_t primary_delta;
    int16_t secondary_delta;
    int16_t hot_side_approach;
    int16_t cold_side_approach;

    uint8_t operating_state;
    uint8_t data_quality;
    uint8_t learning_confidence;

    uint8_t recommendation_reason;

} HeatingOptimizerResult_t;
```

IMPORTANT:

This is a conceptual interface example.

Do not copy it blindly.

First inspect the existing firmware conventions and determine the correct temperature representation, data types, units and naming conventions.

If temperatures are represented in tenths of a degree Celsius, preserve that representation consistently.

The final recommendation MUST be an integer Celsius value.

The output SHOULD also provide a human-readable explanation through the existing user-interface mechanism.

# 14. INTERNAL STATE MODEL

Use an explicit state model.

Proposed logical states:

```text
INITIALIZING
COLLECTING_DATA
LEARNING
NORMAL_OPERATION
DEFROST
TRANSITION
SENSOR_ERROR
DATA_INSUFFICIENT
RECOMMENDATION_READY
```

The implementation MAY combine or rename states if the existing firmware architecture suggests a better structure.

However, state transitions MUST be explicit and deterministic.

Do not allow invalid data or defrost periods to silently enter normal learning.

# 15. DATA PERSISTENCE

\<storage>

&#x20; \<objective>     Preserve useful learned information across firmware restarts.   \</objective>

\<potential_data>
\- Learned operating points.
\- Historical supply-temperature levels.
\- Associated indoor temperature trends.
\- Learning confidence.
\- Last recommendation timestamp.
\- Last accepted operating level.
\</potential_data>

&#x20; \<requirements>     First inspect the existing non-volatile storage mechanisms.

```
Reuse existing storage infrastructure where possible.

Avoid unnecessary flash writes.

Avoid excessive flash erase/write cycles.

Use a versioned data structure if persistent learning data is implemented.

Validate stored data during startup.

Handle corrupted or incompatible stored data safely.
```

&#x20; \</requirements>

&#x20; \<fallback>
&#x20;   If suitable persistence infrastructure does not exist, identify this as an integration requirement rather than silently introducing an unsafe storage implementation.
&#x20; \</fallback>

\</storage>

# 16. ERROR HANDLING AND SAFETY

The following conditions MUST prevent unreliable optimization decisions:

```yaml
invalid_conditions:
  - invalid_sensor_value
  - missing_sensor_data
  - stale_sensor_data
  - sensor_disagreement
  - suspected_defrost
  - defrost_recovery
  - insufficient_learning_data
  - unstable_heat_exchanger_operation
  - insufficient_observation_time
```

Required behavior:

```text
IF data_is_unreliable:
    suppress_recommendation

IF defrost_is_active:
    suppress_recommendation
    suspend_learning

IF learning_confidence_is_low:
    use_conservative_decision_logic

IF no_meaningful_change_is_required:
    do_not_generate_recommendation
```

The optimizer MUST never automatically control the heat pump.

# 17. TEST REQUIREMENTS

The implementation must be testable independently of the physical heating system.

Create test scenarios for:

```yaml
test_cases:

  - id: T01
    description: stable_indoor_temperature_within_comfort_range

  - id: T02
    description: persistent_indoor_temperature_decrease

  - id: T03
    description: persistent_indoor_temperature_increase

  - id: T04
    description: indoor_temperature_below_comfort_range

  - id: T05
    description: indoor_temperature_above_comfort_range

  - id: T06
    description: normal_heat_exchanger_operation

  - id: T07
    description: abnormal_heat_exchanger_temperature_relationships

  - id: T08
    description: suspected_defrost

  - id: T09
    description: defrost_recovery_period

  - id: T10
    description: invalid_or_missing_sensor_data

  - id: T11
    description: insufficient_learning_history

  - id: T12
    description: manual_supply_temperature_change

  - id: T13
    description: firmware_restart_with_persisted_learning

  - id: T14
    description: daily_recommendation_frequency_limit

  - id: T15
    description: supply_recommendation_boundary_validation
```

Verify that:

- The algorithm does not oscillate unnecessarily.
- Defrost does not corrupt learning.
- Short-term fluctuations do not trigger recommendations.
- The indoor comfort target is respected.
- Recommendations stay within 25–45 °C.
- Recommendations use integer Celsius values.
- Invalid data cannot generate recommendations.
- The daily recommendation limit works correctly.
- Existing firmware functionality remains unaffected.

# 18. IMPLEMENTATION QUALITY REQUIREMENTS

\<implementation_quality>

\<code_quality>
\- Follow existing naming conventions.
\- Use clear interfaces.
\- Keep functions small and focused.
\- Avoid unnecessary global variables.
\- Avoid code duplication.
\- Document non-obvious calculations.
\- Document configurable thresholds.
\</code_quality>

&#x20; \<memory>
&#x20;   \- Static allocation only.
&#x20;   \- Fixed-size buffers.
&#x20;   \- No dynamic allocation.
&#x20; \</memory>

&#x20; \<performance>     - Low CPU usage.     - Predictable execution time.     - No blocking operations.   \</performance>

&#x20; \<integration>     - Reuse existing sensor variables.     - Reuse existing timing mechanisms.     - Reuse existing storage infrastructure.     - Reuse existing user-interface output mechanisms.     - Avoid modifying unrelated firmware functionality.   \</integration>

\</implementation_quality>

# 19. EXPECTED FINAL IMPLEMENTATION

After approval of the specification analysis, the implementation should deliver:

1. A standalone heating optimizer module integrated into the existing firmware.
2. Clearly defined input and output interfaces.
3. Sensor validation and filtering.
4. Defrost detection and recovery handling.
5. Heat exchanger analysis.
6. Indoor temperature trend analysis.
7. Lightweight adaptive building response learning.
8. A recommendation decision engine.
9. Recommendation frequency control.
10. Safe handling of invalid or insufficient data.
11. Persistent learning data if supported by existing infrastructure.
12. Tests or test scenarios.
13. Technical documentation.

# 20. FINAL COPILOT INSTRUCTION

\<final_instruction priority="ABSOLUTE">

PHASE 1 — ANALYSIS ONLY

Read the complete specification.

Analyze the existing firmware.

Do not write or modify any code.

Do not create files.

Return:

- Your understanding of the requested system.
- Proposed architecture.
- Data flow.
- Internal state model.
- Proposed decision logic.
- Proposed learning model.
- Defrost detection approach.
- Integration points.
- Missing information.
- Technical risks.
- Implementation plan.

Identify any contradictions or requirements that cannot be reliably implemented with the available hardware and data.

Do not invent missing hardware capabilities or sensor measurements.

Wait for explicit user approval.

PHASE 2 — IMPLEMENTATION

Only after explicit approval:

Implement the agreed design in the existing firmware.

Preserve unrelated functionality.

Build and test the project where the existing development environment permits.

Report all changed files, implemented functions, limitations and test results.

\</final_instruction>

---

END OF SPECIFICATION
