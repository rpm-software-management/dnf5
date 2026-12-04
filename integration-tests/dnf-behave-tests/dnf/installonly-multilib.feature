Feature: Apply the installonly limit independently to each architecture


Background:
  Given I use repository "upgrade-multilib"
    And I configure dnf with
        | key               | value              |
        | installonlypkgs   | duplicate-versions |
        | installonly_limit | 2                  |
    And I successfully execute dnf with args "install duplicate-versions-1.0-1.x86_64 duplicate-versions-1.0-1.i686"


Scenario: Both architectures can be upgraded without removing protected packages within their limit
   When I execute dnf with args "--setopt=protected_packages=duplicate-versions upgrade duplicate-versions"
   Then the exit code is 0
    And Transaction is following
        | Action  | Package                           |
        | install | duplicate-versions-0:2.0-1.i686   |
        | install | duplicate-versions-0:2.0-1.x86_64 |


Scenario: Old installonly cleanup retains the latest version of each architecture
  Given I successfully execute dnf with args "upgrade duplicate-versions"
   When I execute dnf with args "remove --oldinstallonly --limit=1"
   Then the exit code is 0
    And Transaction is following
        | Action | Package                           |
        | remove | duplicate-versions-0:1.0-1.i686   |
        | remove | duplicate-versions-0:1.0-1.x86_64 |
