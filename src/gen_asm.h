#ifndef GEN_ASM_H_
#define GEN_ASM_H_

#include "ir.h"
#include "errors.h"
#include "mlib.h"
#include "tokenizer.h"
#include "parser.h"


enum x64_regs {
	ax, bx, cx, dx,
	di, si,
	r8, r9, r10, r11, r12, r13, r14, r15, 
	regs_count
};

typedef struct Memory_Place {
	int stack_place;
} Memory_Place;

typedef struct ASM_Info {
	int stack_size;
	int syms_cap;
	Memory_Place * syms_mem_places;
	bool regs_in_use[regs_count];
} ASM_Info;

struct Generated_Atom {
	char * gen_code;
	char * gen_name;
};


void append_var_onto_stack(ASM_Info * info, const IR_Atom atom) {
	int id = get_atom_id(atom);
	if (info->syms_cap <= id) {
		info->syms_cap = id + 1;
		info->syms_mem_places = srealloc(info->syms_mem_places, sizeof(*info->syms_mem_places) * info->syms_cap);
	}

	int atom_size = get_size_of_type(get_type_of_atom(atom));
	info->stack_size -= atom_size;
	info->syms_mem_places[id].stack_place = info->stack_size;
}

int append_var_onto_function_args(ASM_Info * info, const IR_Atom atom, int args_stack_size) {
	int id = get_atom_id(atom);
	if (info->syms_cap <= id) {
		info->syms_cap = id + 1;
		info->syms_mem_places = srealloc(info->syms_mem_places, sizeof(*info->syms_mem_places) * info->syms_cap);
	}

	int atom_size = get_size_of_type(get_type_of_atom(atom));
	info->syms_mem_places[id].stack_place = args_stack_size;
	return atom_size;
}

char * reg_to_str(enum x64_regs reg, int size) {
	char * byte1_regs[regs_count] = {
		[ax] = "al",
		[bx] = "bl",
		[cx] = "cl",
		[dx] = "dl",
		[di] = "dil",
		[si] = "sil",
	};
	char * byte2_regs[regs_count] = {
		[ax] = "ax",
		[bx] = "bx",
		[cx] = "cx",
		[dx] = "dx",
		[di] = "di",
		[si] = "si",
	};
	char * byte4_regs[regs_count] = {
		[ax] = "eax",
		[bx] = "ebx",
		[cx] = "ecx",
		[dx] = "edx",
		[di] = "edi",
		[si] = "esi",
	};
	char * byte8_regs[regs_count] = {
		[ax] = "rax",
		[bx] = "rbx",
		[cx] = "rcx",
		[dx] = "rdx",
		[di] = "rdi",
		[si] = "rsi",
	};
	char ** regs[] = {NULL, byte1_regs, byte2_regs, NULL, byte4_regs, NULL, NULL, NULL, byte8_regs};
	if (regs[size] == NULL) {
		implementation_error("tried to get a register with a size which is not a power of 2 or allowed");
	}
	return regs[size][reg];
}

char * get_free_reg(const ASM_Info * info, int size) {
	char * free_reg = NULL;
	for (int reg = 0; reg < regs_count; reg++) {
		if (!info->regs_in_use[reg]) {
			free_reg = reg_to_str(reg, size);
			break;
		}
	}
	if (free_reg == NULL) {
		implementation_error("could not get a free register");
	}
	return free_reg;
}

// generates the code for moving bytes in the stack
void move_bytes(FILE * file, const ASM_Info * info, int src_place, int dest_place, int n) {
	if (n % 8 == 0) {
		char * free_reg = get_free_reg(info, U64_sz);
		for (int i = 0; i < n; i += 8) {
			fprintf(file, "\tmov %s, qword [rbp+%d]\n", free_reg, src_place + i);
			fprintf(file, "\tmov qword [rbp+%d], %s\n", dest_place + i, free_reg);
		}
	} else {
		char * free_reg = get_free_reg(info, U8_sz);
		for (int i = 0; i < n; i++) {
			fprintf(file, "\tmov %s, byte [rbp+%d]\n", free_reg, src_place + i);
			fprintf(file, "\tmov byte [rbp+%d], %s\n", dest_place + i, free_reg);
		}
	}
}

int get_atom_mem_place(const ASM_Info * info, const IR_Atom atom) {
	return info->syms_mem_places[get_atom_id(atom)].stack_place;
}

// generates an atom and puts it on top on the stack
void put_atom_on_stack(FILE * file, ASM_Info * info, const IR_Atom atom) {
	if (atom.atom_type == atom_number_type) {
		fprintf(file, "\tmov qword [rbp+%d], %d\n", info->stack_size, number_token_to_int(atom.atom_value.atom_number_value));
	} else if (atom.atom_type == atom_variable_type && atom.atom_value.atom_variable_value.is_function_defined) {
		fprintf(file, "\tmov qword [rbp+%d], ", info->stack_size);
		add_token_to_file(file, atom.atom_value.atom_variable_value.name);
		fprintf(file, "\n");
	} else if (atom.atom_type == atom_variable_type || atom.atom_type == atom_temp_var_type) {
		int atom_size = get_size_of_type(get_type_of_atom(atom));
		move_bytes(file, info, get_atom_mem_place(info, atom), info->stack_size, atom_size);
	} else if (atom.atom_type == atom_array_type) {
		int begin_stack_size = info->stack_size;

		int elements_count = atom.atom_value.atom_array_value.elements_count;
		int element_size = get_size_of_type(atom.atom_value.atom_array_value.type)/elements_count;
		for (int i = 0; i < elements_count; i++) {
			IR_Atom element = atom.atom_value.atom_array_value.elements[i];
			put_atom_on_stack(file, info, element);
			info->stack_size += element_size;
		}

		info->stack_size = begin_stack_size;
	} else {
		implementation_error("generating this type of atom is not implemented");
	}
}

// returns the place where the value is stored
struct Generated_Atom gen_atom(const ASM_Info * info, const IR_Atom atom, bool can_name_be_number) {
	char * gen_code = NULL;
	char * gen_name = NULL;

	if (atom.atom_type == atom_number_type) {
		if (can_name_be_number) {
			gen_code = smalloc(1); gen_code[0] = '\0';

			gen_name = smalloc(64); // FIX: adjust size to the string
			sprintf(gen_name, "%d", number_token_to_int(atom.atom_value.atom_number_value));
		} else {
			char * free_reg = get_free_reg(info, U64_sz);

			gen_code = smalloc(64); // FIX: adjust size to the string
			sprintf(gen_code, "\tmov %s, %d\n", free_reg, number_token_to_int(atom.atom_value.atom_number_value));

			gen_name = smalloc(strlen(free_reg) + 1);
			sprintf(gen_name, "%s", free_reg);
		}
	} else if (atom.atom_type == atom_variable_type && atom.atom_value.atom_variable_value.is_function_defined) {
		if (can_name_be_number) {
			gen_code = smalloc(1); gen_code[0] = '\0';

			char * tmp_buff = token_to_string(atom.atom_value.atom_variable_value.name);
			gen_name = smalloc(strlen(tmp_buff) + 1);
			sprintf(gen_name, "%s", tmp_buff);
			free(tmp_buff);
		} else {
			char * free_reg = get_free_reg(info, U64_sz);

			gen_code = smalloc(256); // FIX: adjust size to the string
			char * tmp_buff = token_to_string(atom.atom_value.atom_variable_value.name);
			sprintf(gen_code, "\tmov %s, %s\n", free_reg, tmp_buff);
			free(tmp_buff);

			gen_name = smalloc(strlen(free_reg) + 1);
			sprintf(gen_name, "%s", free_reg);
		}
	} else if (atom.atom_type == atom_variable_type || atom.atom_type == atom_temp_var_type) {
		if (get_size_of_type(get_type_of_atom(atom)) != U64_sz) {
			implementation_error("could not generate an atom whose size is not 8 bytes");
		}

		char * free_reg = get_free_reg(info, U64_sz);

		gen_code = smalloc(64); // FIX: adjust size to the string
		sprintf(gen_code, "\tmov %s, qword [rbp+%d]\n", free_reg, get_atom_mem_place(info, atom));

		gen_name = smalloc(strlen(free_reg) + 1);
		sprintf(gen_name, "%s", free_reg);
	} else if (atom.atom_type == atom_array_type) {
		// FIX:
		implementation_error("generating array atom is not implemented");
	} else {
		implementation_error("generating this type of atom is not implemented");
	}

	return (struct Generated_Atom){gen_code, gen_name};
}


void gen_ASM_stmt(FILE * file, const Op op, ASM_Info * info) {
	switch (op.op_type) {
		case op_print_type: {
			IR_Atom print_val = op.op_value.op_print_value->value;

			if (print_val.atom_type == atom_number_type) {
				fprintf(file, "\tmov qword [rbp+%d], %d\n", info->stack_size-U64_sz, number_token_to_int(print_val.atom_value.atom_number_value));
				fprintf(file, "\tlea rsi, [rbp+%d]\n", info->stack_size-U64_sz);
			} else if (print_val.atom_type == atom_variable_type || print_val.atom_type == atom_temp_var_type) {
				fprintf(file, "\tlea rsi, [rbp+%d]\n", get_atom_mem_place(info, print_val));
			} else {
				implementation_error("this type of atom is not implemented, print");
			}
			fprintf(file, "\tmov rdi, 1\n");
			fprintf(file, "\tmov rdx, 1\n");
			fprintf(file, "\tmov rax, 1\n");
			fprintf(file, "\tsyscall\n");

			break;
		}

		case op_exit_type: {
			IR_Atom exit_val = op.op_value.op_exit_value->value;

			if (exit_val.atom_type == atom_number_type) {
				fprintf(file, "\tmov rdi, %d\n", number_token_to_int(exit_val.atom_value.atom_number_value));
			} else if (exit_val.atom_type == atom_variable_type || exit_val.atom_type == atom_temp_var_type) {
				fprintf(file, "\tmov rdi, qword [rbp+%d]\n", get_atom_mem_place(info, exit_val));
			} else {
				implementation_error("this type of atom is not implemented, exit");
			}
			fprintf(file, "\tmov rax, 60\n");
			fprintf(file, "\tsyscall\n");

			break;
		}

		case op_var_decl_type: {
			IR_Atom value = op.op_value.op_var_decl_value->value;
			IR_Atom var = op.op_value.op_var_decl_value->var;

			append_var_onto_stack(info, var);
			put_atom_on_stack(file, info, value);

			break;
		}

		case op_mov_type: {
			IR_Atom value = op.op_value.op_mov_value->value;
			IR_Atom dest = op.op_value.op_mov_value->dest;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
				put_atom_on_stack(file, info, value);
			} else if (dest.atom_type == atom_variable_type) {
				int src_place;
				if (value.atom_type == atom_temp_var_type || value.atom_type == atom_variable_type) {
					src_place = get_atom_mem_place(info, value);
				} else {
					put_atom_on_stack(file, info, value);
					src_place = info->stack_size;
				}

				int dest_place = get_atom_mem_place(info, dest);
				int n = get_size_of_type(get_type_of_atom(value));
				move_bytes(file, info, src_place, dest_place, n);
			} else {
				implementation_error("this type of atom is not implemented, mov dest");
			}

			break;
		}

		case op_add_type: {
			IR_Atom dest = op.op_value.op_add_value->dest;
			IR_Atom lhs = op.op_value.op_add_value->lhs;
			IR_Atom rhs = op.op_value.op_add_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, add dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// move the lhs to the destination
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov qword [rbp+%d], %s\n", stack_place, atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// add the rhs to the destination
			atom_code = gen_atom(info, rhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tadd qword [rbp+%d], %s\n", stack_place, atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			break;
		}

		case op_sub_type: {
			IR_Atom dest = op.op_value.op_sub_value->dest;
			IR_Atom lhs = op.op_value.op_sub_value->lhs;
			IR_Atom rhs = op.op_value.op_sub_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, sub dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// move the lhs to the destination
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov qword [rbp+%d], %s\n", stack_place, atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// sub the rhs to the destination
			atom_code = gen_atom(info, rhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tsub qword [rbp+%d], %s\n", stack_place, atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			break;
		}

		case op_mul_type: {
			IR_Atom dest = op.op_value.op_mul_value->dest;
			IR_Atom lhs = op.op_value.op_mul_value->lhs;
			IR_Atom rhs = op.op_value.op_mul_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, mul dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// put the lhs in rax for the multiplication
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// multiply by the rhs
			info->regs_in_use[ax] = true;
			atom_code = gen_atom(info, rhs, false);
			info->regs_in_use[ax] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmul %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// store the result of the multiplication
			fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);

			break;
		}

		case op_div_type: {
			IR_Atom dest = op.op_value.op_div_value->dest;
			IR_Atom lhs = op.op_value.op_div_value->lhs;
			IR_Atom rhs = op.op_value.op_div_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, div dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// put the lhs in rax for the division
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// divide by the rhs
			info->regs_in_use[ax] = true;
			info->regs_in_use[dx] = true;
			atom_code = gen_atom(info, rhs, false);
			info->regs_in_use[ax] = false;
			info->regs_in_use[dx] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\txor rdx, rdx\n");
			fprintf(file, "\tdiv %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// store the result of the division
			fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);

			break;
		}

		case op_mod_type: {
			IR_Atom dest = op.op_value.op_mod_value->dest;
			IR_Atom lhs = op.op_value.op_mod_value->lhs;
			IR_Atom rhs = op.op_value.op_mod_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, mod dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// put the lhs in rax for the modulo
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// divide by the rhs
			info->regs_in_use[ax] = true;
			info->regs_in_use[dx] = true;
			atom_code = gen_atom(info, rhs, false);
			info->regs_in_use[ax] = false;
			info->regs_in_use[dx] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\txor rdx, rdx\n");
			fprintf(file, "\tdiv %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// store the remainder of the division
			fprintf(file, "\tmov qword [rbp+%d], rdx\n", stack_place);

			break;
		}

		case op_bigger_type: {
			IR_Atom dest = op.op_value.op_bigger_value->dest;
			IR_Atom lhs = op.op_value.op_bigger_value->lhs;
			IR_Atom rhs = op.op_value.op_bigger_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, bigger dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// move the lhs to the destination
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// compare the rhs
			info->regs_in_use[ax] = true;
			atom_code = gen_atom(info, rhs, true);
			info->regs_in_use[ax] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tcmp rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// store the result
			fprintf(file, "\tmov rax, 0\n");
			fprintf(file, "\tseta al\n");
			fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);

			break;
		}

		case op_smaller_type: {
			IR_Atom dest = op.op_value.op_smaller_value->dest;
			IR_Atom lhs = op.op_value.op_smaller_value->lhs;
			IR_Atom rhs = op.op_value.op_smaller_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, smaller dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// move the lhs to the destination
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// compare the rhs
			info->regs_in_use[ax] = true;
			atom_code = gen_atom(info, rhs, true);
			info->regs_in_use[ax] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tcmp rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// store the result
			fprintf(file, "\tmov rax, 0\n");
			fprintf(file, "\tsetb al\n");
			fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);

			break;
		}

		case op_equal_type: {
			IR_Atom dest = op.op_value.op_equal_value->dest;
			IR_Atom lhs = op.op_value.op_equal_value->lhs;
			IR_Atom rhs = op.op_value.op_equal_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, equal dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			// move the lhs to the destination
			struct Generated_Atom atom_code = gen_atom(info, lhs, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// compare the rhs
			info->regs_in_use[ax] = true;
			atom_code = gen_atom(info, rhs, true);
			info->regs_in_use[ax] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tcmp rax, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// store the result
			fprintf(file, "\tmov rax, 0\n");
			fprintf(file, "\tsete al\n");
			fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);

			break;
		}

		case op_access_type: {
			IR_Atom dest = op.op_value.op_access_value->dest;
			IR_Atom array = op.op_value.op_access_value->lhs;
			IR_Atom index = op.op_value.op_access_value->rhs;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, access dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			int element_size = get_size_of_type(get_type_of_atom(dest));

			// get the address of the array
			fprintf(file, "\tlea rax, [rbp+%d]\n", get_atom_mem_place(info, array));

			// get the index
			info->regs_in_use[ax] = true;
			struct Generated_Atom atom_code = gen_atom(info, index, true);
			info->regs_in_use[ax] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov rbx, %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			// adjust the index by the array element size
			if (element_size != 8) {
				implementation_error("can not access an array whose elements are not of size 8");
			}
			fprintf(file, "\tlea rbx, [rbx*%d]\n", element_size);

			// get the value
			fprintf(file, "\tmov rax, qword [rax+rbx]\n");
			fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);

			break;
		}

		case op_label_type: {
			char * label = op.op_value.op_label_value->label_name;
			fprintf(file, ".%s:\n", label);
			break;
		}

		case op_jmp_type: {
			char * label = op.op_value.op_jmp_value->label_name;
			fprintf(file, "\tjmp .%s\n", label);
			break;
		}

		case op_jmpz_type: {
			IR_Atom condition = op.op_value.op_jmpz_value->condition;
			char * label = op.op_value.op_jmpz_value->label_name;

			struct Generated_Atom atom_code = gen_atom(info, condition, false);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tcmp %s, 0\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			fprintf(file, "\tjz .%s\n", label);

			break;
		}

		case op_addr_type: {
			IR_Atom var = op.op_value.op_addr_value->var;
			IR_Atom dest = op.op_value.op_addr_value->dest;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, addr dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			fprintf(file, "\tlea rax, [rbp+%d]\n", get_atom_mem_place(info, var));
			fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);

			break;
		}

		case op_deref_type: {
			IR_Atom value = op.op_value.op_deref_value->value;
			IR_Atom dest = op.op_value.op_deref_value->dest;

			if (dest.atom_type == atom_temp_var_type) {
				append_var_onto_stack(info, dest);
			} else if (dest.atom_type != atom_variable_type) {
				implementation_error("this type of atom is not implemented, deref dest");
			}
			int stack_place = get_atom_mem_place(info, dest);

			int dest_size = get_size_of_type(get_type_of_atom(dest));
			if (dest_size % 8 != 0) {
				implementation_error("could not dereference a value whose size is not a multiple of 8");
			}

			info->regs_in_use[ax] = true;
			struct Generated_Atom atom_code = gen_atom(info, value, true);
			info->regs_in_use[ax] = false;
			fprintf(file, "%s", atom_code.gen_code);
			for (int i = 0; i < dest_size; i += 8) {
				fprintf(file, "\tmov rax, qword [%s + %d]\n", atom_code.gen_name, i);
				fprintf(file, "\tmov qword [rbp+%d + %d], rax\n", stack_place, i);
			}
			free(atom_code.gen_code); free(atom_code.gen_name);

			break;
		}

		case op_store_type: {
			IR_Atom value = op.op_value.op_mov_value->value;
			IR_Atom dest = op.op_value.op_mov_value->dest;

			int value_size = get_size_of_type(get_type_of_atom(value));
			if (value_size != 8) {
				implementation_error("could not store a value whose size is no 8");
			}

			struct Generated_Atom atom_code;
			atom_code = gen_atom(info, dest, true);
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tlea rdi, qword [%s]\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			info->regs_in_use[di] = true;
			atom_code = gen_atom(info, value, true);
			info->regs_in_use[di] = false;
			fprintf(file, "%s", atom_code.gen_code);
			fprintf(file, "\tmov qword [rdi], %s\n", atom_code.gen_name);
			free(atom_code.gen_code); free(atom_code.gen_name);

			break;
		}

		case op_fn_call_type: {
			IR_Atom func_name = op.op_value.op_fn_call_value->func;
			bool returns_val = op.op_value.op_fn_call_value->returns_val;
			int args_count = op.op_value.op_fn_call_value->args_count;
			IR_Atom * args = op.op_value.op_fn_call_value->args;

			// FIX: handle the calling convention in a better way
			char * sysV_regs[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
			int free_reg_idx = 0;
			// skip the first 2 values because they hold the return address and stack pointer
			int stack_args_size = 2*U64_sz;
			info->regs_in_use[di] = true;
			info->regs_in_use[si] = true;
			info->regs_in_use[bx] = true;
			info->regs_in_use[cx] = true;
			info->regs_in_use[r8] = true;
			info->regs_in_use[r9] = true;
			if (returns_val) {
				IR_Atom return_val = op.op_value.op_fn_call_value->return_val;

				if (return_val.atom_type == atom_temp_var_type) {
					append_var_onto_stack(info, return_val);
				} else if (return_val.atom_type != atom_variable_type) {
					implementation_error("this type of atom is not implemented, equal return value");
				}
				int ret_place = get_atom_mem_place(info, return_val);

				if (get_size_of_type(get_type_of_atom(op.op_value.op_fn_call_value->return_val)) > 16) {
					fprintf(file, "\tlea %s, [rbp+%d]\n", sysV_regs[free_reg_idx], ret_place);
					free_reg_idx++;
				}
			}
			for (int i = 0; i < args_count; i++) {
				if (get_size_of_type(get_type_of_atom(args[i])) == 8) {
					struct Generated_Atom arg_code = gen_atom(info, args[i], true);
					fprintf(file, "%s", arg_code.gen_code);
					fprintf(file, "\tmov %s, %s\n", sysV_regs[free_reg_idx], arg_code.gen_name);
					free(arg_code.gen_code); free(arg_code.gen_name);
					free_reg_idx++;
				} else {
					// FIX: this only works for variables but not for values
					int atom_place = get_atom_mem_place(info, args[i]);
					stack_args_size += append_var_onto_function_args(info, args[i], stack_args_size);
					for (int j = 0; j < get_size_of_type(get_type_of_atom(args[i])); j += U64_sz) {
						fprintf(file, "\tmov rax, qword [rbp+%d]\n", atom_place + j);
						fprintf(file, "\tmov qword [rsp+%d], rax\n", j);
					}
				}
			}
			info->regs_in_use[di] = false;
			info->regs_in_use[si] = false;
			info->regs_in_use[bx] = false;
			info->regs_in_use[cx] = false;
			info->regs_in_use[r8] = false;
			info->regs_in_use[r9] = false;

			fprintf(file, "\tcall ");
			if (func_name.atom_value.atom_variable_value.is_function_defined) {
				add_token_to_file(file, func_name.atom_value.atom_variable_value.name);
			} else {
				fprintf(file, "[rbp+%d]", get_atom_mem_place(info, func_name));
			}
			fprintf(file, "\n");

			if (returns_val) {
				IR_Atom return_val = op.op_value.op_fn_call_value->return_val;
				int return_val_size = get_size_of_type(get_type_of_atom(return_val));

				int stack_place = get_atom_mem_place(info, return_val);

				if (return_val_size > 16) {
					// function that return a value whose size is bigger than 16 have to return a pointer to the address of where the return value was stored
					// we can ignore it
				}
				else if (return_val_size == 16) {
					fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);
					fprintf(file, "\tmov qword [rbp+%d], rdx\n", stack_place + U64_sz);
				}
				else {
					fprintf(file, "\tmov qword [rbp+%d], rax\n", stack_place);
				}
			}

			break;
		}

		case op_fn_def_type:
			// functions are defined in a first pass
			break;

		case op_return_type: {
			bool returns_val = op.op_value.op_return_value->returns_value;
			if (returns_val) {
				IR_Atom value = op.op_value.op_return_value->value;
				int value_size = get_size_of_type(get_type_of_atom(value));

				if (value_size > 16) {
					// FIX: this only works for variables but not for values
					int atom_place = get_atom_mem_place(info, value);
					fprintf(file, "\tmov rax, qword [rbp+%d]\n", -U64_sz);
					// TODO: put this in a more general function for moving memory
					info->regs_in_use[ax] = true;
					char * free_reg = get_free_reg(info, U8_sz);
					info->regs_in_use[ax] = false;
					for (int i = 0; i < value_size; i++) {
						fprintf(file, "\tmov %s, byte [rbp+%d]\n", free_reg, atom_place + i);
						fprintf(file, "\tmov byte [rax+%d], %s\n", i, free_reg);
					}
				} else if (value_size == 16) {
					// FIX: this only works for variables but not for values
					int atom_place = get_atom_mem_place(info, value);
					fprintf(file, "\tmov rax, qword [rbp+%d]\n", atom_place);
					fprintf(file, "\tmov rdx, qword [rbp+%d]\n", atom_place+U64_sz);
				} else {
					struct Generated_Atom atom_code;
					atom_code = gen_atom(info, value, true);
					fprintf(file, "%s", atom_code.gen_code);
					fprintf(file, "\tmov rax, %s\n", atom_code.gen_name);
					free(atom_code.gen_code); free(atom_code.gen_name);
				}
			}
			fprintf(file, "\tjmp .FN_RET\n");
		}
	}
}

int function_frame_size(const Op_Fn_def fn_def) {
	// FIX: pretty sure this function does not calculate the size correctly
	//		and it could say less and make the program crash
	int frame_size = 0;
	// arguments are put in the stack so they are treated like variables
	for (int i = 0; i < fn_def.args_count; i++) {
		frame_size += get_size_of_type(get_type_of_atom(fn_def.args[i]));
	}

	int max_atom_size = 0;

	for (int i = 0; i < fn_def.ops.ops_count; i++) {
		Op op = fn_def.ops.ops[i];
		switch (op.op_type) {
			case op_label_type:
			case op_jmp_type:
			case op_jmpz_type:
			case op_fn_def_type:
			case op_store_type:
			case op_return_type:
				break;

			case op_print_type:
				IR_Atom print_val = op.op_value.op_print_value->value;
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(print_val)));
				break;

			case op_exit_type:
				IR_Atom exit_val = op.op_value.op_exit_value->value;
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(exit_val)));
				break;

			case op_var_decl_type: {
				IR_Atom var = op.op_value.op_var_decl_value->var;
				IR_Atom value = op.op_value.op_var_decl_value->value;
				frame_size += get_size_of_type(get_type_of_atom(var));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(value)));
				break;
			}

			case op_mov_type: {
				IR_Atom dest = op.op_value.op_mov_value->dest;
				IR_Atom value = op.op_value.op_mov_value->value;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(value)));
				break;
			}

			case op_add_type: {
				IR_Atom dest = op.op_value.op_add_value->dest;
				IR_Atom lhs = op.op_value.op_add_value->lhs;
				IR_Atom rhs = op.op_value.op_add_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_sub_type: {
				IR_Atom dest = op.op_value.op_sub_value->dest;
				IR_Atom lhs = op.op_value.op_sub_value->lhs;
				IR_Atom rhs = op.op_value.op_sub_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_mul_type: {
				IR_Atom dest = op.op_value.op_mul_value->dest;
				IR_Atom lhs = op.op_value.op_mul_value->lhs;
				IR_Atom rhs = op.op_value.op_mul_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_div_type: {
				IR_Atom dest = op.op_value.op_div_value->dest;
				IR_Atom lhs = op.op_value.op_div_value->lhs;
				IR_Atom rhs = op.op_value.op_div_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_mod_type: {
				IR_Atom dest = op.op_value.op_mod_value->dest;
				IR_Atom lhs = op.op_value.op_mod_value->lhs;
				IR_Atom rhs = op.op_value.op_mod_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_bigger_type: {
				IR_Atom dest = op.op_value.op_bigger_value->dest;
				IR_Atom lhs = op.op_value.op_bigger_value->lhs;
				IR_Atom rhs = op.op_value.op_bigger_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_smaller_type: {
				IR_Atom dest = op.op_value.op_smaller_value->dest;
				IR_Atom lhs = op.op_value.op_smaller_value->lhs;
				IR_Atom rhs = op.op_value.op_smaller_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_equal_type: {
				IR_Atom dest = op.op_value.op_equal_value->dest;
				IR_Atom lhs = op.op_value.op_equal_value->lhs;
				IR_Atom rhs = op.op_value.op_equal_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(lhs)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(rhs)));
				break;
			}

			case op_addr_type: {
				IR_Atom dest = op.op_value.op_addr_value->dest;
				IR_Atom var = op.op_value.op_addr_value->var;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(var)));
				break;
			}

			case op_deref_type: {
				IR_Atom dest = op.op_value.op_deref_value->dest;
				IR_Atom value = op.op_value.op_deref_value->value;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(value)));
				break;
			}

			case op_access_type: {
				IR_Atom dest = op.op_value.op_access_value->dest;
				IR_Atom array = op.op_value.op_access_value->lhs;
				IR_Atom index = op.op_value.op_access_value->rhs;
				frame_size += get_size_of_type(get_type_of_atom(dest));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(array)));
				max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(index)));
				break;
			}

			case op_fn_call_type: {
				bool returns_val = op.op_value.op_fn_call_value->returns_val;
				if (returns_val) {
					IR_Atom return_val = op.op_value.op_fn_call_value->return_val;
					frame_size += get_size_of_type(get_type_of_atom(return_val));
				}

				int args_count = op.op_value.op_fn_call_value->args_count;
				IR_Atom * args = op.op_value.op_fn_call_value->args;
				for (int i = 0; i < args_count; i++) {
					max_atom_size = MAX(max_atom_size, get_size_of_type(get_type_of_atom(args[i])));
				}

				break;
			}
		}
	}
	return frame_size + max_atom_size;
}

void gen_ASM_func(FILE * out_file, const Op_Fn_def fn_def) {
	int frame_size = function_frame_size(fn_def);

	// set up the stack
	add_token_to_file(out_file, fn_def.fn_name.atom_value.atom_variable_value.name);
	fprintf(out_file, ":\n");
	fprintf(out_file, "\tpush rbp\n");
	fprintf(out_file, "\tmov rbp, rsp\n");
	fprintf(out_file, "\tsub rsp, %d\n\n", frame_size);

	ASM_Info fn_info = {0};
	// FIX: handle the calling convention better
	// putting the parements in the stack as variables
	char * sysV_regs[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
	int free_reg_idx = 0;
	// skip the first couple values because they hold internal pointers
	int stack_args_size = 2*U64_sz;
	Flat_Func_type fn_type = *get_type_of_atom(fn_def.fn_name).elements[0].type_value.flat_func_value;
	if (fn_type.returns_value && get_size_of_type(fn_type.return_type) > 16) {
		// if the function returns a value that can not fit in registers pass a hidden parameter where the function can return to
		fn_info.stack_size -= U64_sz;
		fprintf(out_file, "\tmov qword [rbp+%d], %s\n", fn_info.stack_size, sysV_regs[free_reg_idx]);
		free_reg_idx++;
	}
	for (int i = 0; i < fn_def.args_count; i++) {
		if (get_size_of_type(get_type_of_atom(fn_def.args[i])) == 8 && free_reg_idx < (int)COUNT(sysV_regs)) {
			append_var_onto_stack(&fn_info, fn_def.args[i]);
			fprintf(out_file, "\tmov qword [rbp+%d], %s\n", fn_info.stack_size, sysV_regs[free_reg_idx]);
			free_reg_idx++;
		} else {
			stack_args_size += append_var_onto_function_args(&fn_info, fn_def.args[i], stack_args_size);
		}
	}
	fprintf(out_file, "\n");

	// generating the function code
	for (int j = 0; j < fn_def.ops.ops_count; j++) {
		gen_ASM_stmt(out_file, fn_def.ops.ops[j], &fn_info);
		fprintf(out_file, "\n");
	}

	// the end of the function
	fprintf(out_file, ".FN_RET:\n");		
	fprintf(out_file, "\tadd rsp, %d\n", frame_size);
	fprintf(out_file, "\tpop rbp\n");
	fprintf(out_file, "\tret\n\n\n");

}

void gen_ASM_code(const IR ir, const char * out_file_name) {
	FILE * out_file = create_file(out_file_name);

	fprintf(out_file, "bits 64\n");
	fprintf(out_file, "default rel\n");
	fprintf(out_file, "global _start\n\n");

	for (int i = 0; i < ir.ops.ops_count; i++) {
		Op op = ir.ops.ops[i];
		if (op.op_type != op_fn_def_type) continue;

		Op_Fn_def fn_def = *op.op_value.op_fn_def_value;
		gen_ASM_func(out_file, fn_def);
	}


	fprintf(out_file, "_start:\n");
	fprintf(out_file, "\tmov rbp, rsp\n");
	fprintf(out_file, "\tsub rsp, 0x1000\n\n"); // FIX: remove

	ASM_Info info = {0};
	info.stack_size = -8;
	for (int i = 0; i < ir.ops.ops_count; i++) {
		Op op = ir.ops.ops[i];
		if (op.op_type == op_fn_def_type) continue;

		gen_ASM_stmt(out_file, op, &info);
		fprintf(out_file, "\n");
	}
	fprintf(out_file, "\n\tmov rax, 60\n");
	fprintf(out_file, "\txor rdi, rdi\n");
	fprintf(out_file, "\tsyscall\n");

	fclose(out_file);
}

#endif
