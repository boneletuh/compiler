#ifndef GEN_C_H_
#define GEN_C_H_

#include "ir.h"
#include "errors.h"
#include "mlib.h"
#include "tokenizer.h"
#include "parser.h"


bool generating_func_decl = false;


void gen_C_type(FILE * file, const Flat_Type type) {
	static const char * inner_decl = NULL;

	if (type.elements_count == 0) {
		if (inner_decl != NULL) {
			fprintf(file, "%s", inner_decl);
		}
		return;
	}

	int last_idx = type.elements_count -1;
	switch (type.elements[last_idx].type_type) {
		case flat_primitive_type:
			fprintf(file, "uint64_t ");
			Flat_Type the_rest_type;
			the_rest_type.elements_count = type.elements_count - 1;
			the_rest_type.elements = type.elements;
			gen_C_type(file, the_rest_type);
			break;

		case flat_ptr_type:
			Flat_Type pointed_type;
			pointed_type.elements_count = type.elements_count - 1;
			pointed_type.elements = type.elements;
			fprintf(file, "*");
			gen_C_type(file, pointed_type);
			break;
		
		case flat_array_type:
			Flat_Type array_element_type;
			array_element_type.elements_count = type.elements_count - 1;
			array_element_type.elements = type.elements;

			if (generating_func_decl) {
				// decay arrays to pointers in function definitions
				fprintf(file, "*");
				gen_C_type(file, array_element_type);
			} else {
				if (array_element_type.elements_count != 0) {
					fprintf(file, "(");
				}
				gen_C_type(file, array_element_type);
				if (array_element_type.elements_count != 0) {
					fprintf(file, ")");
				}
				fprintf(file, "[%d]", type.elements[last_idx].type_value.flat_array_length);
			}
			break;
		
		case flat_func_type:
			Flat_Func_type func_type = *type.elements[last_idx].type_value.flat_func_value;
			Flat_Type type_beginning;
			type_beginning.elements_count = type.elements_count - 1;
			type_beginning.elements = type.elements;

			bool was_func_decl = generating_func_decl;
			generating_func_decl = false;

			char buf[4096];
			FILE * mem = fmemopen(buf, sizeof(buf), "w");

			fprintf(mem, "(*");
			const char * saved_inner_decl = inner_decl;
			inner_decl = NULL;
			gen_C_type(mem, type_beginning);
			inner_decl = saved_inner_decl;
			fprintf(mem, ")(");

			int i = 0;
			for (; i < func_type.args_count; i++) {
				if (i != 0) {
					fprintf(mem, ", ");
				}
				const char * saved_inner_decl = inner_decl;
				inner_decl = NULL;
				gen_C_type(mem, func_type.args_type[i]);
				inner_decl = saved_inner_decl;
			}
			if (func_type.returns_value && func_type.return_type.elements[0].type_type == flat_array_type) {
				if (i != 0) {
					fprintf(mem, ", ");
				}
				fprintf(mem, "void *");
			}
			fprintf(mem, ")");
			fclose(mem);

			if (func_type.returns_value) {
				if (func_type.return_type.elements[0].type_type == flat_array_type) {
					fprintf(file, "void *%s", buf);
				} else {
					const char * saved_inner_decl = inner_decl;
					inner_decl = buf;
					gen_C_type(file, func_type.return_type);
					inner_decl = saved_inner_decl;
				}
			} else {
				fprintf(file, "void %s", buf);
			}

			generating_func_decl = was_func_decl;
			break;
	}
}


void gen_C_atom(FILE * file, const IR_Atom atom) {
	switch (atom.atom_type) {
		case atom_temp_var_type:
			fprintf(file, "_tmp%lu", atom.atom_value.atom_temp_var_value.id);
			break;

		case atom_variable_type:
			if (atom.atom_value.atom_variable_value.is_global) {
				add_token_to_file(file, atom.atom_value.atom_variable_value.name);
			} else {
				fprintf(file, "_var%lu", atom.atom_value.atom_variable_value.id);
			}
			break;

		case atom_number_type:
			add_token_to_file(file, atom.atom_value.atom_number_value);
			break;

		case atom_array_type:
			fprintf(file, "(");
			gen_C_type(file, get_type_of_atom(atom));
			fprintf(file, "){");
			for (int i = 0; i < atom.atom_value.atom_array_value.elements_count; i++) {
				if (i != 0) {
					fprintf(file, ", ");
				}
				gen_C_atom(file, atom.atom_value.atom_array_value.elements[i]);
			}
			fprintf(file, "}");
			break;

		case atom_func_literal_type:
			add_token_to_file(file, atom.atom_value.atom_func_literal_value);
			break;
	}
}

void gen_C_var_decl(FILE * file, const IR_Atom var, const Flat_Type type) {
	static const char * inner_decl = NULL;

	if (type.elements_count == 0) {
		if (inner_decl == NULL) {
			// if all the type is written, write the name of the var
			gen_C_atom(file, var);
			return;
		} else {
			fprintf(file, "%s", inner_decl);
			return;
		}
	}

	int last_idx = type.elements_count -1;
	switch (type.elements[last_idx].type_type) {
		case flat_primitive_type:
			fprintf(file, "uint64_t ");
			Flat_Type the_rest_type;
			the_rest_type.elements_count = type.elements_count - 1;
			the_rest_type.elements = type.elements;
			gen_C_var_decl(file, var, the_rest_type);
			break;

		case flat_ptr_type:
			Flat_Type pointed_type;
			pointed_type.elements_count = type.elements_count - 1;
			pointed_type.elements = type.elements;
			fprintf(file, "*");
			gen_C_var_decl(file, var, pointed_type);
			break;
		
		case flat_array_type:
			Flat_Type array_element_type;
			array_element_type.elements_count = type.elements_count - 1;
			array_element_type.elements = type.elements;

			if (generating_func_decl) {
				// when generating functions take into account that arrays decay into pointers
				fprintf(file, "*");
				gen_C_var_decl(file, var, array_element_type);
			} else {
				if (array_element_type.elements_count != 0) {
					fprintf(file, "(");
				}
				gen_C_var_decl(file, var, array_element_type);
				if (array_element_type.elements_count != 0) {
					fprintf(file, ")");
				}
				fprintf(file, "[%d]", type.elements[last_idx].type_value.flat_array_length);
			}

			break;
		
		case flat_func_type:
			Flat_Func_type func_type = *type.elements[last_idx].type_value.flat_func_value;
			Flat_Type type_beginning;
			type_beginning.elements_count = type.elements_count - 1;
			type_beginning.elements = type.elements;

			bool was_func_decl = generating_func_decl;
			generating_func_decl = false;

			char buf[4096];
			FILE * mem = fmemopen(buf, sizeof(buf), "w");

			if (!was_func_decl) {
				fprintf(mem, "(*");
			}
			gen_C_var_decl(mem, var, type_beginning);
			if (!was_func_decl) {
				fprintf(mem, ")");
			}

			fprintf(mem, "(");
			int i = 0;
			for (; i < func_type.args_count; i++) {
				if (i != 0) {
					fprintf(mem, ", ");
				}
				if (was_func_decl) {
					if (func_type.args_name != NULL) {
						const char * saved_inner_decl = inner_decl;
						inner_decl = NULL;
						gen_C_var_decl(mem, func_type.args_name[i], func_type.args_type[i]);
						inner_decl = saved_inner_decl;
					}
				} else {
					gen_C_type(mem, func_type.args_type[i]);
				}
			}
			if (func_type.returns_value && func_type.return_type.elements[0].type_type == flat_array_type) {
				// if the function returns an array, put an extra parameter where the return value will be written to
				// because C does not allow to return arrays
				if (i != 0) {
					fprintf(mem, ", ");
				}
				fprintf(mem, "void * _ret_ptr");
			}
			fprintf(mem, ")");
			fclose(mem);

			// Emit return type wrapped around `buf`
			if (func_type.returns_value) {
				if (func_type.return_type.elements[0].type_type == flat_array_type) {
					fprintf(file, "void *%s", buf);
				} else {
					const char * saved_inner_decl = inner_decl;
					inner_decl = buf;
					gen_C_var_decl(file, var, func_type.return_type);
					inner_decl = saved_inner_decl;
				}
			} else {
				fprintf(file, "void %s", buf);
			}

			generating_func_decl = was_func_decl;
			break;
	}
}

void gen_C_stmt(FILE * file, const Op op) {
	switch (op.op_type) {
		case op_print_type:
			IR_Atom print_val = op.op_value.op_print_value->value;
			fprintf(file, " putchar(");
			gen_C_atom(file, print_val);
			fprintf(file, "&0xff);\n");
			break;

		case op_exit_type:
			IR_Atom exit_val = op.op_value.op_exit_value->value;
			fprintf(file, " exit(");
			gen_C_atom(file, exit_val);
			fprintf(file, ");\n");
			break;

		case op_add_type: {
			IR_Atom dest = op.op_value.op_add_value->dest;
			IR_Atom lhs = op.op_value.op_add_value->lhs;
			IR_Atom rhs = op.op_value.op_add_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			if (get_type_of_atom(dest).elements[0].type_type == flat_ptr_type) {
				fprintf(file, "(void*)(");
			}
			if (get_type_of_atom(lhs).elements[0].type_type == flat_ptr_type) {
				fprintf(file, "(uint64_t)");
			}
			gen_C_atom(file, lhs);
			fprintf(file, " + ");
			if (get_type_of_atom(rhs).elements[0].type_type == flat_ptr_type) {
				fprintf(file, "(uint64_t)");
			}
			gen_C_atom(file, rhs);
			if (get_type_of_atom(dest).elements[0].type_type == flat_ptr_type) {
				fprintf(file, ")");
			}
			fprintf(file, ";\n");
			break;
		}

		case op_sub_type: {
			IR_Atom dest = op.op_value.op_sub_value->dest;
			IR_Atom lhs = op.op_value.op_sub_value->lhs;
			IR_Atom rhs = op.op_value.op_sub_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, " - ");
			gen_C_atom(file, rhs);
			fprintf(file, ";\n");
			break;
		}

		case op_mul_type: {
			IR_Atom dest = op.op_value.op_mul_value->dest;
			IR_Atom lhs = op.op_value.op_mul_value->lhs;
			IR_Atom rhs = op.op_value.op_mul_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, " * ");
			gen_C_atom(file, rhs);
			fprintf(file, ";\n");
			break;
		}

		case op_div_type: {
			IR_Atom dest = op.op_value.op_div_value->dest;
			IR_Atom lhs = op.op_value.op_div_value->lhs;
			IR_Atom rhs = op.op_value.op_div_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, " / ");
			gen_C_atom(file, rhs);
			fprintf(file, ";\n");
			break;
		}

		case op_mod_type: {
			IR_Atom dest = op.op_value.op_mod_value->dest;
			IR_Atom lhs = op.op_value.op_mod_value->lhs;
			IR_Atom rhs = op.op_value.op_mod_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, " %% ");
			gen_C_atom(file, rhs);
			fprintf(file, ";\n");
			break;
		}

		case op_var_decl_type: {
			IR_Atom var = op.op_value.op_var_decl_value->var;
			IR_Atom value = op.op_value.op_var_decl_value->value;

			fprintf(file, " ");
			Flat_Type var_type = get_type_of_atom(var);
			if (value.atom_type == atom_array_type) {
				gen_C_var_decl(file, var, var_type);
				fprintf(file, ";\n");

				int element_size = get_size_of_type(var_type)/var_type.elements[0].type_value.flat_array_length;
				for (int i = 0; i < var_type.elements[0].type_value.flat_array_length; i++) {
					fprintf(file, " memcpy(&");
					gen_C_atom(file, var);
					fprintf(file, "[%d], &", i);
					gen_C_atom(file, value.atom_value.atom_array_value.elements[i]);
					fprintf(file, ", %d);\n", element_size);
				}
			} else {
				if (get_type_of_atom(value).elements[0].type_type == flat_array_type) {
					gen_C_var_decl(file, var, var_type);
					fprintf(file, ";\n");

					fprintf(file, " memcpy(");
					gen_C_atom(file, var);
					fprintf(file, ", ");
					gen_C_atom(file, value);
					fprintf(file, ", %d);\n", get_size_of_type(var_type));
				} else {
					gen_C_var_decl(file, var, var_type);
					fprintf(file, " = ");
					gen_C_atom(file, value);
					fprintf(file, ";\n");
				}
			}
			break;
		}

		case op_mov_type: {
			IR_Atom dest = op.op_value.op_mov_value->dest;
			IR_Atom value = op.op_value.op_mov_value->value;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an assigment cant be a constant");
			}

			fprintf(file, " ");
			Flat_Type dest_type = get_type_of_atom(dest);
			if (dest_type.elements[0].type_type == flat_array_type) {
				if (dest.atom_type != atom_variable_type) {
					gen_C_var_decl(file, dest, dest_type);
					fprintf(file, " = {0};\n");
				}
				fprintf(file, " memcpy(");
				gen_C_atom(file, dest);
				fprintf(file, ", ");
				gen_C_atom(file, value);
				fprintf(file, ", %d);\n", get_size_of_type(get_type_of_atom(dest)));
			} else {
				if (dest.atom_type != atom_variable_type) {
					gen_C_var_decl(file, dest, dest_type);
				} else {
					gen_C_atom(file, dest);
				}
				fprintf(file, " = ");
				gen_C_atom(file, value);
				fprintf(file, ";\n");
			}
			break;
		}

		case op_jmpz_type: {
			IR_Atom cond = op.op_value.op_jmpz_value->condition;
			char * label = op.op_value.op_jmpz_value->label_name;
			fprintf(file, " if (!");
			gen_C_atom(file, cond);
			fprintf(file, ") goto %s;\n", label);
			break;
		}

		case op_label_type: {
			char * label = op.op_value.op_label_value->label_name;
			fprintf(file, " %s:\n", label);
			break;
		}

		case op_jmp_type: {
			char * label = op.op_value.op_jmp_value->label_name;
			fprintf(file, " goto %s;\n", label);
			break;
		}

		case op_bigger_type: {
			IR_Atom dest = op.op_value.op_bigger_value->dest;
			IR_Atom lhs = op.op_value.op_bigger_value->lhs;
			IR_Atom rhs = op.op_value.op_bigger_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, " > ");
			gen_C_atom(file, rhs);
			fprintf(file, ";\n");
			break;
		}

		case op_smaller_type: {
			IR_Atom dest = op.op_value.op_smaller_value->dest;
			IR_Atom lhs = op.op_value.op_smaller_value->lhs;
			IR_Atom rhs = op.op_value.op_smaller_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, " < ");
			gen_C_atom(file, rhs);
			fprintf(file, ";\n");
			break;
		}

		case op_equal_type: {
			IR_Atom dest = op.op_value.op_equal_value->dest;
			IR_Atom lhs = op.op_value.op_equal_value->lhs;
			IR_Atom rhs = op.op_value.op_equal_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, " == ");
			gen_C_atom(file, rhs);
			fprintf(file, ";\n");
			break;
		}

		case op_access_type: {
			IR_Atom dest = op.op_value.op_access_value->dest;
			IR_Atom lhs = op.op_value.op_access_value->lhs;
			IR_Atom rhs = op.op_value.op_access_value->rhs;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an add operation cant be a constant");
			}
			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = ");
			gen_C_atom(file, lhs);
			fprintf(file, "[");
			gen_C_atom(file, rhs);
			fprintf(file, "];\n");
			break;
		}

		case op_addr_type: {
			IR_Atom dest = op.op_value.op_addr_value->dest;
			IR_Atom var = op.op_value.op_addr_value->var;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an addr operation cant be a constant");
			}
			if (!(var.atom_type == atom_temp_var_type || var.atom_type == atom_variable_type)) {
				implementation_error("the source of an addr operation cant be a constant");
			}

			fprintf(file, " ");
			gen_C_var_decl(file, dest, get_type_of_atom(dest));
			fprintf(file, " = &");
			gen_C_atom(file, var);
			fprintf(file, ";\n");
			break;
		}

		case op_deref_type: {
			IR_Atom dest = op.op_value.op_mov_value->dest;
			IR_Atom value = op.op_value.op_mov_value->value;
			if (!(dest.atom_type == atom_temp_var_type || dest.atom_type == atom_variable_type)) {
				implementation_error("the destination of an assigment cant be a constant");
			}
			fprintf(file, " ");
			Flat_Type dest_type = get_type_of_atom(dest);
			if (dest_type.elements[0].type_type == flat_array_type) {
				gen_C_var_decl(file, dest, dest_type);
				fprintf(file, ";\n");
				for (int i = 0; i < dest_type.elements[0].type_value.flat_array_length; i++) {
					fprintf(file, " (");
					gen_C_atom(file, dest);
					fprintf(file, ")[%d] = (*", i);

					gen_C_atom(file, value);
					fprintf(file, ")[%d];\n", i);
				}
			} else {
				gen_C_var_decl(file, dest, dest_type);
				fprintf(file, " = *");
				gen_C_atom(file, value);
				fprintf(file, ";\n");
			}
			break;
		}

		case op_store_type: {
			IR_Atom dest = op.op_value.op_mov_value->dest;
			IR_Atom value = op.op_value.op_mov_value->value;

			Flat_Type dest_type = get_type_of_atom(dest);

			Flat_Type dest_pointed_type;
			dest_pointed_type.elements_count = dest_type.elements_count - 1;
			dest_pointed_type.elements = smalloc(sizeof(*dest_pointed_type.elements) * dest_pointed_type.elements_count);
			memcpy(dest_pointed_type.elements, dest_type.elements, sizeof(*dest_pointed_type.elements) * dest_pointed_type.elements_count);

			if (dest_type.elements[1].type_type == flat_array_type) {
				fprintf(file, " memcpy(");
				gen_C_atom(file, dest);
				fprintf(file, ", &");
				gen_C_atom(file, value);
				fprintf(file, ", %d);\n", get_size_of_type(dest_pointed_type));
			} else {
				fprintf(file, " *");
				gen_C_atom(file, dest);
				fprintf(file, " = ");
				gen_C_atom(file, value);
				fprintf(file, ";\n");
			}
			break;
		}

		case op_fn_def_type:
			// functions definitions are generated before, separated from other statements
			break;


		case op_return_type: {
			bool returns_val = op.op_value.op_return_value->returns_value;
			if (returns_val) {
				IR_Atom return_val = op.op_value.op_return_value->value;
				if (get_type_of_atom(return_val).elements[0].type_type == flat_array_type) {
					fprintf(file, " memcpy(_ret_ptr, ");
					gen_C_atom(file, return_val);
					fprintf(file, ", %d);\n", get_size_of_type(get_type_of_atom(return_val)));
					fprintf(file, " return _ret_ptr");
				} else {
					fprintf(file, " return ");
					gen_C_atom(file, return_val);
				}
			} else {
				fprintf(file, " return");
			}
			fprintf(file, ";\n");
			break;
		}

		case op_fn_call_type: {
			Op_Fn_call fn_call = *op.op_value.op_fn_call_value;

			fprintf(file, " ");

			if (fn_call.returns_val && get_type_of_atom(fn_call.return_val).elements[0].type_type == flat_array_type) {
				gen_C_var_decl(file, fn_call.return_val, get_type_of_atom(fn_call.return_val));
				fprintf(file, ";\n");

				fprintf(file, " (void)");
				gen_C_atom(file, fn_call.func);
				fprintf(file, "(");
				int i = 0;
				for (; i < fn_call.args_count; i++) {
					if (i != 0) {
						fprintf(file, ", ");
					}
					gen_C_atom(file, fn_call.args[i]);
				}
				if (i != 0) {
					fprintf(file, ", ");
				}
				gen_C_atom(file, fn_call.return_val);
				fprintf(file, ");\n");
			} else {
				if (fn_call.returns_val) {
					gen_C_var_decl(file, fn_call.return_val, get_type_of_atom(fn_call.return_val));
					fprintf(file, " = ");
				}
				gen_C_atom(file, fn_call.func);
				fprintf(file, "(");
				for (int i = 0; i < fn_call.args_count; i++) {
					if (i != 0) {
						fprintf(file, ", ");
					}
					gen_C_atom(file, fn_call.args[i]);
				}
				fprintf(file, ");\n");
			}
			break;
		}
	}
}

void gen_C_fn_def(FILE * file, const Op_Fn_def op_fn) {
	Flat_Type fn_type = get_type_of_atom(op_fn.fn_name);
	if (fn_type.elements_count != 1 || fn_type.elements[0].type_type != flat_func_type) {
		implementation_error("a function can only have a function type");
	}

	generating_func_decl = true;
	gen_C_var_decl(file, op_fn.fn_name, fn_type);
	generating_func_decl = false;

	fprintf(file, " {\n");
	for (int i = 0; i < op_fn.ops.ops_count; i++) {
		gen_C_stmt(file, op_fn.ops.ops[i]);
	}
	fprintf(file, "}\n\n");

}

void gen_C_code(const IR ir, const char * out_file_name) {
	FILE * out_file = create_file(out_file_name);

	fprintf(out_file, "#include <stdlib.h>\n");
	fprintf(out_file, "#include <stdio.h>\n");
	fprintf(out_file, "#include <stdint.h>\n");
	fprintf(out_file, "#include <string.h>\n\n");

	for (int i = 0; i < ir.ops.ops_count; i++) {
		Op op = ir.ops.ops[i];
		if (op.op_type == op_fn_def_type) {
			Op_Fn_def op_fn_def = *op.op_value.op_fn_def_value;
			gen_C_fn_def(out_file, op_fn_def);
		}
	}

	fprintf(out_file, "int main() {\n");
	for (int i = 0; i < ir.ops.ops_count; i++) {
		Op op = ir.ops.ops[i];
		if (op.op_type == op_fn_def_type) continue;

		gen_C_stmt(out_file, op);
	}
	fprintf(out_file, "}\n");

	fclose(out_file);
}

#endif