#ifndef COMMON
    #include "common.c"
#endif


typedef enum TMDirection {
    TMDIR_LEFT = -1,
    TMDIR_RIGHT = 1
} TMDirection;

#define HALT_STATE (-1)

/**
* One instruction for a turing machine. For halt states, the write/direction can be anything, but this code
* defaults them to 1R.
*
* The next state can be any invalid state. This can mean it can be negative, or larger than the maximum state.
* This means you can use H or Z for the halt state for smaller machines, or -1 for larger ones. The code in this file sets them to -1 by default.
*/
typedef struct Instruction {
    int next_state;
    int write;
    TMDirection direction;
} Instruction;

typedef struct TuringMachine {
    int state_count;
    int symbol_count;
    Instruction* instructions;
} TuringMachine;

typedef struct TMSimulation {
    TuringMachine machine;
    int current_state;
    u8* tape;
    u64 tape_size;
    u64 current_position;
} TMSimulation;

/**
* Parses a TM code of the form 1RB0LA_...
* Only accepts capital letters. Only supports up to 10 symbols and 26 states. Accepts "---" notation to denote halt states.
*/
TuringMachine tm_code_to_machine(Arena* tm_arena, String tm_code) {
    int current = arena_save(tm_arena);
    int num_symbols = 0;
    int num_states = 0;

    for (int i = 0; i < tm_code.length; i++) {
        if (tm_code.str[i] == '_') {
            if (i % 3 == 0) {
                num_symbols = i / 3;
            } else {
                num_symbols = 0;
            }
            break;
        }
    }
    
    for (int i = 0; i < tm_code.length; i++) {
        if (tm_code.str[i] == '_') {
            num_states++;
        }
    }
    if (num_states == 0 || num_symbols == 0) { goto EXIT_ERR_CASE; }

    num_states++;

    Instruction* instructions = arena_alloc(tm_arena, sizeof(*instructions) * num_symbols * num_states);
    if (instructions == NULL) { goto EXIT_ERR_CASE; }


    int current_instruction = 0;
    for (int i = 0; i < tm_code.length; i += 3) {
        if (tm_code.str[i] == '_') { i++; }
        if (i + 2 >= tm_code.length) { goto EXIT_ERR_CASE; }

        /* WRITE */
        if (tm_code.str[i] >= '0' && tm_code.str[i] <= '9') {
            instructions[current_instruction].write = (int)(tm_code.str[i] - '0');
        } else {
            if (tm_code.str[i] == '-') {
                instructions[current_instruction].write = 1;
            } else {
                goto EXIT_ERR_CASE;
            }
        }

        /* MOVE */
        if (tm_code.str[i + 1] == 'R' || tm_code.str[i + 1] == 'L') {
            instructions[current_instruction].direction = (tm_code.str[i] == 'R') ? TMDIR_RIGHT : TMDIR_LEFT;
        } else {
            if (tm_code.str[i + 1] == '-') {
                instructions[current_instruction].direction = TMDIR_RIGHT;
            } else {
                goto EXIT_ERR_CASE;
            }
        }

        /* NEXT STATE */
        if (tm_code.str[i + 2] <= 'Z' && tm_code.str[i + 2] >= 'A') {
            instructions[current_instruction].next_state = tm_code.str[i + 2] - 'A';
        } else {
            if (tm_code.str[i + 2] == '-') {
                instructions[current_instruction].next_state = HALT_STATE;
            } else {
                goto EXIT_ERR_CASE;
            }
        }

        current_instruction++;
    }
    if (current_instruction != num_states * num_symbols) { goto EXIT_ERR_CASE; }

    return (TuringMachine) {
        .instructions = instructions,
        .state_count = num_states,
        .symbol_count = num_symbols
    };

EXIT_ERR_CASE:
    arena_restore(tm_arena, current);
    return (TuringMachine) {0};
}

typedef enum TMSimResult {
    /* Machine simulated without error and without halting */
    TMSIM_OK,
    /* Machine halted during simulation */
    TMSIM_HALT,
    /* Simulation could not be completed as the tape ran out of memory */
    TMSIM_OOM,
    /* Simulation ran into a miscellaneous error. e.g. invalid simulation parameter */
    TMSIM_ERR,
} TMSimResult;

TMSimResult tm_simulate_steps(TMSimulation* simulation, u64 step_count) {
    if (NEVER(simulation == NULL || simulation->machine.instructions == NULL || simulation->tape == NULL)) { return TMSIM_ERR; }

    for (u64 i = 0; i < step_count; i++) {
        if (simulation->current_position >= simulation->tape_size || simulation->current_position < 0) {
            return TMSIM_OOM;
        }
    }
}