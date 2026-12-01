#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <qemu-plugin.h>

QEMU_PLUGIN_EXPORT int qemu_plugin_version = QEMU_PLUGIN_VERSION;

#define COMPLETION_ADDRESS 0x43C

static struct qemu_plugin_scoreboard *scoreboard;
static qemu_plugin_u64 instruction_count;
static bool reported = false;

static void report_at_completion(unsigned int vcpu_index, void *userdata)
{
    if (reported) {
        return;
    }

    reported = true;

    uint64_t total = qemu_plugin_u64_sum(instruction_count);
    char output[160];

    snprintf(output, sizeof(output),
             "AUTOCORE_INSTRUCTION_COUNT=%" PRIu64 "\n", total);

    qemu_plugin_outs(output);
}

static void count_instructions(qemu_plugin_id_t id,
                               struct qemu_plugin_tb *tb)
{
    size_t count = qemu_plugin_tb_n_insns(tb);

    for (size_t i = 0; i < count; i++) {
        struct qemu_plugin_insn *insn =
            qemu_plugin_tb_get_insn(tb, i);

        if (qemu_plugin_insn_vaddr(insn) == COMPLETION_ADDRESS) {
            qemu_plugin_register_vcpu_insn_exec_cb(
                insn,
                report_at_completion,
                QEMU_PLUGIN_CB_NO_REGS,
                NULL
            );
        } else {
            qemu_plugin_register_vcpu_insn_exec_inline_per_vcpu(
                insn,
                QEMU_PLUGIN_INLINE_ADD_U64,
                instruction_count,
                1
            );
        }
    }
}

QEMU_PLUGIN_EXPORT int qemu_plugin_install(
    qemu_plugin_id_t id,
    const qemu_info_t *info,
    int argc,
    char **argv)
{
    scoreboard = qemu_plugin_scoreboard_new(sizeof(uint64_t));

    if (scoreboard == NULL) {
        return -1;
    }

    instruction_count = qemu_plugin_scoreboard_u64(scoreboard);

    qemu_plugin_register_vcpu_tb_trans_cb(
        id,
        count_instructions
    );

    return 0;
}
