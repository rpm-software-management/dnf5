Feature: Choose the boot time source for the reboot hint

Background:
    Given I set environment variable "DBUS_SYSTEM_BUS_ADDRESS" to "unix:path=/nonexistent/dnf-test-bus"

Scenario Outline: Get a reboot hint without systemd
     When I execute dnf with args "needs-restarting --boottimesource=<source>"
     Then the exit code is 0
      And stdout contains "Reboot should not be necessary."

Examples:
    | source |
    | auto   |
    | kernel |
    | pid1   |

Scenario: Report a failure when the explicitly selected source is unavailable
     When I execute dnf with args "needs-restarting --boottimesource=systemd"
     Then the exit code is 1
      And stderr contains "Cannot determine boot time from source \"systemd\"."

Scenario: Reject an unknown boot time source
     When I execute dnf with args "needs-restarting --boottimesource=unknown"
     Then the exit code is 1
      And stderr contains "Enum option value \"unknown\" not allowed"

Scenario Outline: Boot time overrides apply only to the reboot hint
     When I execute dnf with args "needs-restarting --boottimesource=kernel <mode>"
     Then the exit code is 2
      And stderr contains "not allowed together"

Examples:
    | mode        |
    | --services  |
    | --processes |
