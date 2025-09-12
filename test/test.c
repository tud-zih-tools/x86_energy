#include <x86_energy.h>

#include <stdio.h>
#include <unistd.h>

static char* granularity_name(enum x86_energy_granularity granularity)
{
    switch (granularity)
    {
    case X86_ENERGY_GRANULARITY_THREAD:
        return "CPU";
    case X86_ENERGY_GRANULARITY_CORE:
        return "Core";
    case X86_ENERGY_GRANULARITY_MODULE:
        return "Module";
    case X86_ENERGY_GRANULARITY_DIE:
        return "Die";
    case X86_ENERGY_GRANULARITY_SOCKET:
        return "Socket";
    case X86_ENERGY_GRANULARITY_SYSTEM:
        return "System";
    default:
        return "Unknown";
    }
}

static char* counter_name(enum x86_energy_counter counter)
{
    switch (counter)
    {
    case X86_ENERGY_COUNTER_PCKG:
        return "Package";
    case X86_ENERGY_COUNTER_CORES:
        return "Cores";
    case X86_ENERGY_COUNTER_DRAM:
        return "DRAM";
    case X86_ENERGY_COUNTER_GPU:
        return "GPU";
    case X86_ENERGY_COUNTER_PLATFORM:
        return "Platform";
    case X86_ENERGY_COUNTER_SINGLE_CORE:
        return "Single Core";
    default:
        return "Unknown";
    }
}

int main()
{
    x86_energy_architecture_node_t* hw_root = x86_energy_init_architecture_nodes();
    x86_energy_print(hw_root, 0);

    x86_energy_mechanisms_t* a = x86_energy_get_avail_mechanism();
    if (a && a->name)
    {
        printf("Architecture: %s\n", a->name);
    } else {
        fprintf(stderr, "Error: %s", x86_energy_error_string());
        return 1;
    }
    for (size_t i = 0; i < a->nr_avail_sources; i++)
    {
        printf(" Testing source %s\n", a->avail_sources[i].name);
        int ret = a->avail_sources[i].init();
        if (ret != 0)
        {
            printf("  Init failed\n");
            continue;
        }
        for (int j = 0; j < X86_ENERGY_COUNTER_SIZE; j++)
        {
            if (a->source_granularities[j] >= X86_ENERGY_GRANULARITY_SIZE)
                continue;
            printf("  Trying counter %s with granularity %s and %d counter(s)\n",
                   counter_name(j), granularity_name(a->source_granularities[j]),
                   x86_energy_arch_count(hw_root, a->source_granularities[j]));
            for (int k = 0;
                 k < x86_energy_arch_count(hw_root, a->source_granularities[j]); k++)
            {
                x86_energy_single_counter_t t = a->avail_sources[i].setup(j, k);
                if (t == NULL)
                {
                    fprintf(stderr, "Error: Could not add %s counter for %d: %s", counter_name(j), k, x86_energy_error_string());
                    continue;
                }
                printf("   Readings for %s %d\n", counter_name(j), k);
                double value = a->avail_sources[i].read(t);
                printf("    %e\n", value);
                sleep(1);
                double value2 = a->avail_sources[i].read(t);
                printf("    %e\n", value2 - value);
                sleep(1);
                value = a->avail_sources[i].read(t);
                printf("    %e\n", value - value2);
                sleep(1);
                value2 = a->avail_sources[i].read(t);
                printf("    %e\n", value2 - value);
                a->avail_sources[i].close(t);
            }
        }
        a->avail_sources[i].fini();
    }
    x86_energy_free_architecture_nodes(hw_root);
}
