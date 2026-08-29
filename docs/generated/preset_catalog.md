# Preset Catalog (GENERATED — DO NOT EDIT)

Generated from: `params/presets.toml`

Organized by life-safety challenge (Ch. 57 methodology).

## Largest exit blocked by the incident (code-mandated scenario)

- **ID:** `exit_discount`
- **Challenge:** `familiar_exit_bottleneck`
- **Expected outcome:** Evacuation time roughly doubles vs baseline
- **Fire scenario:** {'location': 'primary_means_of_egress', 'blocked_exit': 'largest'}
- **Occupant scenario:** {'route_use': 'familiarity_weighted'}

## 75% of population uses one stair (familiarity-driven)

- **ID:** `route_imbalance`
- **Challenge:** `familiarity_vs_design_capacity`
- **Expected outcome:** Evacuation time increases ~50% vs balanced use
- **Fire scenario:** {'location': 'none_required'}
- **Occupant scenario:** {'route_use_proportions': [0.75, 0.25]}

## No functioning alarm; incident-grade pre-movement distributions

- **ID:** `alarm_absent`
- **Challenge:** `notification_failure`
- **Fire scenario:** {'location': 'any'}
- **Occupant scenario:** {'alarm_quality': 'absent'}

## Staff confirmation + failsafe + phased zones (assembly)

- **ID:** `managed_venue`
- **Challenge:** `staff_mediated_warning`
- **Fire scenario:** {'location': 'any'}
- **Occupant scenario:** {'notification_mode': 'staff_confirmed', 'failsafe_s': 120}

## Hotel/apartment at night; full arousal + preparation model

- **ID:** `sleeping_residential`
- **Challenge:** `sleeping_guests_slow_response`
- **Fire scenario:** {'location': 'guest_room', 'type': 'rapid_flaming_high_hrr'}
- **Occupant scenario:** {'sleeping': True, 'signal_class': 'configurable'}

## Wheelchair/rollator users wait on floor (sprinklered building)

- **ID:** `sprinklered_refuge`
- **Challenge:** `mobility_impaired_no_evac_elevators`
- **Fire scenario:** {'location': 'any'}
- **Occupant scenario:** {'egress_class': 'refuge', 'sprinklered': True}

## Distributed vs. concentrated quick-responders (A/B comparison)

- **ID:** `warden_distribution`
- **Challenge:** `untrained_transitory_population`
- **Fire scenario:** {'location': 'any'}
- **Occupant scenario:** {'staff_placement': 'distributed|concentrated'}

## Sprinkler off for repairs + door open + sleeping occupants

- **ID:** `maintenance_outage`
- **Challenge:** `system_unavailability`
- **Fire scenario:** {'location': 'hotel_room', 'sprinkler': 'off_for_repairs', 'barrier': 'door_open'}
- **Occupant scenario:** {'sleeping': True}
