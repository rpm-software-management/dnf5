@dnf5daemon
@not.with_mode=dnf5
Feature: D-Bus api: session manager

Scenario: Open and close a session
  Given I open a dnf5daemon session
   Then the dnf5daemon session object path matches "^/org/rpm/dnf/v0/[0-9a-f]{32}$"
   When I close the dnf5daemon session
   Then the dnf5daemon session close returns True
   When I close the dnf5daemon session
    And the dnf5daemon session close returns False

Scenario Outline: Opening a session with an invalid releasever option fails
  Given I attempt to open a dnf5daemon session with <option> set to "<value>"
   Then a D-Bus error "org.rpm.dnf.v0.Error" is raised with message "Invalid value of the <option> session option: <value>"

  Examples:
    | option           | value                                     |
    | releasever       | 44&x=/../../../attacker/project/fedora-44 |
    | releasever_major | ..                                        |
    | releasever_minor | 4 4                                       |

Scenario Outline: Opening a session with a valid releasever option succeeds
  Given I attempt to open a dnf5daemon session with <option> set to "<value>"
   Then the dnf5daemon session object path matches "^/org/rpm/dnf/v0/[0-9a-f]{32}$"

  Examples:
    | option           | value     |
    | releasever       | 44        |
    | releasever       | rawhide   |
    | releasever       | 10-stream |
    | releasever_major | 10        |
    | releasever_minor | 1         |
