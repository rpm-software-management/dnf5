Feature: dnf-automatic command_email emitter

Background:
Given I use repository "simple-base"
  And I successfully execute dnf with args "install labirinto"
  And I use repository "simple-updates"


@gh-dnf5-2273
Scenario: dnf-automatic pass multiple recipients as separate arguments
  Given I create file "/etc/dnf/automatic.conf" with
    """
    [commands]
    apply_updates = no
    reboot = never
    [emitters]
    emit_via = command_email
    [command_email]
    email_to = recipient1,recipient2
    command_format = "printf '%s\n' {email_to}"
    """
   When I execute dnf with args "automatic"
   Then the exit code is 0
    And stdout contains lines
    """
    recipient1
    recipient2
    """


@gh-dnf5-2292
Scenario: A failed mail command reports a delivery failure and other emitters still run
Given I create file "/etc/dnf/automatic.conf" with
    """
    [commands]
    download_updates = no
    [emitters]
    emit_via = command_email, stdio
    [command_email]
    command_format = "exit 42"
    """
 When I execute dnf with args "automatic"
 Then the exit code is 3
  And stderr contains "Mail command exited with status 42"
  And stdout contains "packages can be upgraded"


@gh-dnf5-2292
Scenario: SMTP delivery failure has a distinct exit code
Given I create file "/etc/dnf/automatic.conf" with
    """
    [emitters]
    emit_via = email
    [email]
    email_host = 127.0.0.1
    email_port = 1
    """
 When I execute dnf with args "automatic"
 Then the exit code is 3
  And stderr contains "Failed to send email"
