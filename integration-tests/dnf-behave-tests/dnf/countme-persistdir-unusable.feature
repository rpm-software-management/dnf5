Feature: Countme does not break operations when persistdir is not usable

@destructive
Scenario: Countme is skipped gracefully when persistdir cannot be created
  Given I set config option "countme" to "1"
    And I set releasever to "39"
    And I copy repository "dnf-ci-fedora" for modification
    And I use repository "dnf-ci-fedora" as http
    And I set up metalink for repository "dnf-ci-fedora"
    And I set config option "persistdir" to "/dev/null"
    And I start capturing outbound HTTP requests
   When I execute dnf with args "makecache --refresh"
   Then the exit code is 0
    And no HTTP GET request should match
      | path                      |
      | */metalink.xml*&countme=* |
