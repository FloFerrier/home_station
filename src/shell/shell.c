/**
 * @file
 */

#include "shell.h"

#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#define EMBEDDED_CLI_IMPL
#include "ble.h"
#include "console.h"
#include "embedded_cli.h"
#include "fsm.h"
#include "log.h"

#ifndef TEST
#define FOREVER() (1u)
#define STATIC static
#else
int loopCnt;
#define FOREVER() (loopCnt--)
#define STATIC
#endif  // TEST

static void writeChar(EmbeddedCli *embeddedCli, char c) {
    (void)embeddedCli;
    (void)console_send("%c", c);
}

static void reboot(EmbeddedCli *cli, char *args, void *context) {
    (void)cli;
    (void)args;
    (void)context;

    console_send("=== System Reboot ===\r\n");
    fsm_requestNewState(FSM_STATE_REBOOTING);
}

static void rn4871(EmbeddedCli *cli, char *args, void *context) {
    (void)cli;
    (void)context;

    const char *arg1 = embeddedCliGetToken(args, 1);
    if (strcmp(arg1, "$$$") == 0) {
        ble_sendCmdMode();
    } else if (strcmp(arg1, "factory_reset") == 0) {
        ble_sendFactoryReset();
    } else if (strcmp(arg1, "reboot") == 0) {
        ble_sendReboot();
    } else if (strcmp(arg1, "version") == 0) {
        ble_sendVersion();
    } else if (strcmp(arg1, "fake_packet") == 0) {
        ble_sendFakePacket();
    } else if (strcmp(arg1, "advertising") == 0) {
        ble_sendAdvertising();
    } else if (strcmp(arg1, "reset_services") == 0) {
        ble_sendResetServices();
    } else {
        console_send("Incorrect arg ...\r\n");
    }
}

static void logCommand(EmbeddedCli *cli, char *args, void *context) {
    (void)cli;
    (void)context;

    const char *subCommand = embeddedCliGetToken(args, 1);
    const char *levelArg = embeddedCliGetToken(args, 2);

    if ((subCommand == NULL) || (strcmp(subCommand, "level") != 0)) {
        console_send("Usage: log level <trace|info|warn|error>\r\n");
        return;
    }

    if ((levelArg == NULL) || (levelArg[0] == '\0')) {
        console_send("Log level: %s\r\n", log_levelToString(log_getLevel()));
        return;
    }

    if (strcmp(levelArg, "trace") == 0) {
        log_setLevel(LOG_LEVEL_TRACE);
    } else if (strcmp(levelArg, "info") == 0) {
        log_setLevel(LOG_LEVEL_INFO);
    } else if (strcmp(levelArg, "warn") == 0) {
        log_setLevel(LOG_LEVEL_WARN);
    } else if (strcmp(levelArg, "error") == 0) {
        log_setLevel(LOG_LEVEL_ERROR);
    } else {
        console_send("Invalid log level '%s'\r\n", levelArg);
        return;
    }

    console_send("Log level set to %s\r\n", log_levelToString(log_getLevel()));
}

static void printStackUsage(TaskHandle_t task, const char *name,
                            UBaseType_t stackSize) {
    UBaseType_t highWater = uxTaskGetStackHighWaterMark(task);
    UBaseType_t used = stackSize - highWater;
    UBaseType_t percent = (used * 100) / stackSize;
    console_send("%-12s Stack: %4u Used: %3u%% Free: %u\r\n", name, stackSize,
                 percent, highWater);
}

static void stack(EmbeddedCli *cli, char *args, void *context) {
    (void)cli;
    (void)args;
    (void)context;

    console_send("=== Stack Usage ===\r\n");
    printStackUsage(NULL, "ble", 256);
    printStackUsage(NULL, "fsm", 256);
    printStackUsage(NULL, "sampling", 256);
    printStackUsage(NULL, "shell", 256);
}

void shell_task(void *params) {
    (void)params;

    EmbeddedCliConfig *config = embeddedCliDefaultConfig();
    config->maxBindingCount = 16;
    EmbeddedCli *cli = embeddedCliNew(config);
    cli->writeChar = writeChar;
    CliCommandBinding reboot_binding = {.name = "reboot",
                                        .help = "System reboot",
                                        .tokenizeArgs = false,
                                        .context = NULL,
                                        .binding = reboot};
    embeddedCliAddBinding(cli, reboot_binding);
    CliCommandBinding rn4871_binding = {.name = "rn4871",
                                        .help = "RN4871 CLI",
                                        .tokenizeArgs = true,
                                        .context = NULL,
                                        .binding = rn4871};
    embeddedCliAddBinding(cli, rn4871_binding);
    CliCommandBinding stack_binding = {.name = "stack",
                                       .help = "Show stack usage",
                                       .tokenizeArgs = false,
                                       .context = NULL,
                                       .binding = stack};
    embeddedCliAddBinding(cli, stack_binding);

    CliCommandBinding log_binding = {.name = "log",
                                     .help = "Log configuration",
                                     .tokenizeArgs = true,
                                     .context = NULL,
                                     .binding = logCommand};
    embeddedCliAddBinding(cli, log_binding);

    do {
        char character = 0;
        bool reception_is_success = console_receive(&character);
        if (reception_is_success == true) {
            embeddedCliReceiveChar(cli, character);
        }
        embeddedCliProcess(cli);
    } while (FOREVER());
}