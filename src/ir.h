#ifndef IR_H_
#define IR_H_

#include <stdint.h>
#include <stdint.h>

#include "errors.h"
#include "mlib.h"
#include "tokenizer.h"
#include "parser.h"


typedef struct Flat_Type {
	int elements_count;
	struct {
		enum {
			flat_primitive_type,
			flat_ptr_type,
			flat_array_type,
			flat_func_type
		} type_type;
		union {
			int flat_array_length;
			struct Flat_Func_type * flat_func_value;
		} type_value;
	} * elements;
} Flat_Type;

typedef struct Flat_Func_type {
	bool returns_value;
	Flat_Type return_type;
	int args_count;
	Flat_Type * args_type;
	struct IR_Atom * args_name; // only if it is used in a function declaration and the declaration explicitly uses names, otherwise NULL
} Flat_Func_type;

typedef struct IR_Variable {
	Token name;
	Flat_Type type;
	uint64_t id;
	bool is_global;
	bool is_function_defined;
} IR_Variable;

typedef struct IR_Temp_var {
	uint64_t id;
	Flat_Type type;
} IR_Temp_var;

typedef struct IR_Array {
	int elements_count;
	struct IR_Atom * elements;
	Flat_Type type;
} IR_Array;

typedef struct IR_Atom {
	enum {
		atom_temp_var_type,
		atom_variable_type,
		atom_number_type,
		atom_array_type,
		atom_func_literal_type,
	} atom_type;
	union {
		IR_Temp_var atom_temp_var_value;
		IR_Variable atom_variable_value;
		Token atom_number_value;
		IR_Array atom_array_value;
		Token atom_func_literal_value;
	} atom_value;
} IR_Atom;

typedef struct Op_Print {
	IR_Atom value;
} Op_Print;

typedef struct Op_Exit {
	IR_Atom value;
} Op_Exit;

typedef struct Op_Add {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Add;

typedef struct Op_Sub {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Sub;

typedef struct Op_Mul {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Mul;

typedef struct Op_Div {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Div;

typedef struct Op_Mod {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Mod;

typedef struct Op_Access {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Access;

typedef struct Op_Mov {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom value;
} Op_Mov;

typedef struct Op_Var_decl {
	IR_Atom var; // has to be a variable or a temp variable
	IR_Atom value;
} Op_Var_decl;

typedef struct Op_Jmpz {
	IR_Atom condition;
	char * label_name;
} Op_Jmpz;

typedef struct Op_Jmp {
	char * label_name;
} Op_Jmp;

typedef struct Op_Label {
	char * label_name;
} Op_Label;

typedef struct Op_Bigger {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Bigger;

typedef struct Op_Smaller {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Smaller;

typedef struct Op_Equal {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom lhs;
	IR_Atom rhs;
} Op_Equal;

typedef struct Op_Addr {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom var; // has to be a variable or a temp variable
} Op_Addr;

typedef struct Op_Deref {
	IR_Atom dest; // has to be a variable or a temp variable
	IR_Atom value;
} Op_Deref;

typedef struct Op_Store {
	IR_Atom dest;
	IR_Atom value;
} Op_Store;

typedef struct Op_Return {
	bool returns_value;
	IR_Atom value;
} Op_Return;

typedef struct Op_Fn_call {
	IR_Atom func;
	bool returns_val;
	IR_Atom return_val;
	int args_count;
	IR_Atom * args;
} Op_Fn_call;

typedef struct Op {
	enum {
		op_print_type,
		op_exit_type,
		op_add_type,
		op_sub_type,
		op_mul_type,
		op_div_type,
		op_mod_type,
		op_access_type,
		op_var_decl_type,
		op_mov_type,
		op_jmpz_type,
		op_label_type,
		op_jmp_type,
		op_bigger_type,
		op_smaller_type,
		op_equal_type,
		op_addr_type,
		op_deref_type,
		op_store_type,
		op_fn_def_type,
		op_return_type,
		op_fn_call_type
	} op_type;
	union {
		Op_Print * op_print_value;
		Op_Exit * op_exit_value;
		Op_Add * op_add_value;
		Op_Sub * op_sub_value;
		Op_Mul * op_mul_value;
		Op_Div * op_div_value;
		Op_Mod * op_mod_value;
		Op_Var_decl * op_var_decl_value;
		Op_Mov * op_mov_value;
		Op_Jmpz * op_jmpz_value;
		Op_Label * op_label_value;
		Op_Jmp * op_jmp_value;
		Op_Bigger * op_bigger_value;
		Op_Smaller * op_smaller_value;
		Op_Equal * op_equal_value;
		Op_Access * op_access_value;
		Op_Addr * op_addr_value;
		Op_Deref * op_deref_value;
		Op_Store * op_store_value;
		struct Op_Fn_def * op_fn_def_value;
		Op_Return * op_return_value;
		Op_Fn_call * op_fn_call_value;
	} op_value;
} Op;

typedef struct Ops {
	int ops_count;
	Op * ops;
} Ops;

typedef struct Op_Fn_def {
	IR_Atom fn_name;
	int args_count;
	IR_Atom * args;
	Ops ops;
} Op_Fn_def;

typedef struct IR {
	Ops ops;
} IR;


// the size of the native types in bytes
const int U8_sz = 1;
const int U64_sz = 8;
const int PTR_sz = U64_sz;



Flat_Type get_type_of_atom(const IR_Atom atom);

#ifdef DEBUG
void D_print_atom(const IR_Atom atom) {
	switch (atom.atom_type) {
		case atom_temp_var_type:
			fprintf(D_output_file, "#%lu", atom.atom_value.atom_temp_var_value.id);
			break;

		case atom_variable_type:
			D_print_token(atom.atom_value.atom_variable_value.name);
			break;

		case atom_number_type:
			D_print_token(atom.atom_value.atom_number_value);
			break;

		case atom_array_type:
			fprintf(D_output_file, "[");
			for (int i = 0; i < atom.atom_value.atom_array_value.elements_count; i++) {
				if (i != 0) {
					fprintf(D_output_file, ", ");
				}
				D_print_atom(atom.atom_value.atom_array_value.elements[i]);
			}
			fprintf(D_output_file, "]");
			break;

		case atom_func_literal_type:
			D_print_token(atom.atom_value.atom_func_literal_value);
			break;
	}
}

void D_print_flat_type(const Flat_Type type) {
	for (int i = 0; i < type.elements_count; i++) {
		switch (type.elements[i].type_type) {
			case flat_primitive_type:
				fprintf(D_output_file, "u64");
				break;
			
			case flat_ptr_type:
				fprintf(D_output_file, "ptr ");
				break;
			
			case flat_array_type:
				fprintf(D_output_file, "[%d]", type.elements[i].type_value.flat_array_length);
				break;
			
			case flat_func_type:
				fprintf(D_output_file, "fn ");
				if (type.elements[i].type_value.flat_func_value->returns_value) {
					D_print_flat_type(type.elements[i].type_value.flat_func_value->return_type);
				}
				fprintf(D_output_file, "(");
				for (int j = 0; j < type.elements[i].type_value.flat_func_value->args_count; j++) {
					if (j != 0) {
						fprintf(D_output_file, ", ");
					}
					Flat_Type flat = type.elements[i].type_value.flat_func_value->args_type[j];
					D_print_flat_type(flat);
				}
				fprintf(D_output_file, ")");
				break;
		}
	}
}

void D_print_op(const Op op) {
	switch (op.op_type) {
		case op_var_decl_type:
			Op_Var_decl var_decl = *op.op_value.op_var_decl_value;
			fprintf(D_output_file, "decl ");
			D_print_atom(var_decl.var);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(var_decl.var));
			fprintf(D_output_file, ", ");
			D_print_atom(var_decl.value);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(var_decl.value));
			fprintf(D_output_file, "\n");
			break;

		case op_mov_type:
			Op_Mov mov = *op.op_value.op_mov_value;
			fprintf(D_output_file, "mov ");
			D_print_atom(mov.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mov.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(mov.value);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mov.value));
			fprintf(D_output_file, "\n");
			break;

		case op_add_type:
			Op_Add add = *op.op_value.op_add_value;
			fprintf(D_output_file, "add ");
			D_print_atom(add.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(add.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(add.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(add.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(add.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(add.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_sub_type:
			Op_Sub sub = *op.op_value.op_sub_value;
			fprintf(D_output_file, "sub ");
			D_print_atom(sub.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(sub.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(sub.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(sub.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(sub.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(sub.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_mul_type:
			Op_Mul mul = *op.op_value.op_mul_value;
			fprintf(D_output_file, "mul ");
			D_print_atom(mul.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mul.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(mul.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mul.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(mul.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mul.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_div_type:
			Op_Div div = *op.op_value.op_div_value;
			fprintf(D_output_file, "div ");
			D_print_atom(div.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(div.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(div.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(div.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(div.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(div.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_mod_type:
			Op_Mod mod = *op.op_value.op_mod_value;
			fprintf(D_output_file, "mod ");
			D_print_atom(mod.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mod.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(mod.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mod.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(mod.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(mod.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_bigger_type:
			Op_Bigger bigger = *op.op_value.op_bigger_value;
			fprintf(D_output_file, "bigger ");
			D_print_atom(bigger.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(bigger.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(bigger.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(bigger.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(bigger.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(bigger.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_smaller_type:
			Op_Smaller smaller = *op.op_value.op_smaller_value;
			fprintf(D_output_file, "smaller ");
			D_print_atom(smaller.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(smaller.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(smaller.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(smaller.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(smaller.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(smaller.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_equal_type:
			Op_Equal equal = *op.op_value.op_equal_value;
			fprintf(D_output_file, "equ ");
			D_print_atom(equal.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(equal.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(equal.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(equal.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(equal.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(equal.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_access_type:
			Op_Access access = *op.op_value.op_access_value;
			fprintf(D_output_file, "access ");
			D_print_atom(access.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(access.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(access.lhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(access.lhs));
			fprintf(D_output_file, ", ");
			D_print_atom(access.rhs);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(access.rhs));
			fprintf(D_output_file, "\n");
			break;

		case op_print_type:
			Op_Print print = *op.op_value.op_print_value;
			fprintf(D_output_file, "print ");
			D_print_atom(print.value);
			fprintf(D_output_file, "\n");
			break;

		case op_exit_type:
			Op_Exit exit_op = *op.op_value.op_exit_value;
			fprintf(D_output_file, "exit ");
			D_print_atom(exit_op.value);
			fprintf(D_output_file, "\n");
			break;

		case op_addr_type:
			Op_Addr addr = *op.op_value.op_addr_value;
			fprintf(D_output_file, "addr ");
			D_print_atom(addr.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(addr.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(addr.var);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(addr.var));
			fprintf(D_output_file, "\n");
			break;

		case op_deref_type:
			Op_Deref deref = *op.op_value.op_deref_value;
			fprintf(D_output_file, "deref ");
			D_print_atom(deref.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(deref.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(deref.value);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(deref.value));
			fprintf(D_output_file, "\n");
			break;

		case op_store_type:
			Op_Store store = *op.op_value.op_store_value;
			fprintf(D_output_file, "store ");
			D_print_atom(store.dest);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(store.dest));
			fprintf(D_output_file, ", ");
			D_print_atom(store.value);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(store.value));
			fprintf(D_output_file, "\n");
			break;

		case op_jmpz_type:
			Op_Jmpz jmpz = *op.op_value.op_jmpz_value;
			fprintf(D_output_file, "jmpz %s, ", jmpz.label_name);
			D_print_atom(jmpz.condition);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(jmpz.condition));
			fprintf(D_output_file, "\n");
			break;

		case op_jmp_type:
			Op_Jmp jmp = *op.op_value.op_jmp_value;
			fprintf(D_output_file, "jmp %s\n", jmp.label_name);
			break;

		case op_label_type:
			Op_Label label = *op.op_value.op_label_value;
			fprintf(D_output_file, "lbl %s\n", label.label_name);
			break;

		case op_fn_def_type:
			Op_Fn_def fn_def = *op.op_value.op_fn_def_value;
			fprintf(D_output_file, "def ");
			D_print_atom(fn_def.fn_name);
			fprintf(D_output_file, "(");
			for (int i = 0; i < fn_def.args_count; i++) {
				if (i != 0) {
					fprintf(D_output_file, ", ");
				}
				D_print_atom(fn_def.args[i]);
			}
			fprintf(D_output_file, ")");
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(fn_def.fn_name));
			fprintf(D_output_file, "{\n");
			for (int i = 0; i < fn_def.ops.ops_count; i++) {
				fprintf(D_output_file, "\t");
				D_print_op(fn_def.ops.ops[i]);
			}
			fprintf(D_output_file, "}\n\n");
			break;

		case op_return_type:
			Op_Return return_op = *op.op_value.op_return_value;
			fprintf(D_output_file, "ret ");
			if (return_op.returns_value) {
				D_print_atom(return_op.value);
				fprintf(D_output_file, ":");
				D_print_flat_type(get_type_of_atom(return_op.value));
			}
			fprintf(D_output_file, "\n");
			break;
		
		case op_fn_call_type:
			Op_Fn_call fn_call = *op.op_value.op_fn_call_value;
			fprintf(D_output_file, "call ");

			if (fn_call.returns_val) {
				D_print_atom(fn_call.return_val);
				fprintf(D_output_file, ":");
				D_print_flat_type(get_type_of_atom(fn_call.return_val));

				fprintf(D_output_file, ", ");
			} else {
				fprintf(D_output_file, "___, ");
			}

			D_print_atom(fn_call.func);
			fprintf(D_output_file, ":");
			D_print_flat_type(get_type_of_atom(fn_call.func));
			for (int i = 0; i < fn_call.args_count; i++) {
				fprintf(D_output_file, ", ");
				D_print_atom(fn_call.args[i]);
				fprintf(D_output_file, ":");
				D_print_flat_type(get_type_of_atom(fn_call.args[i]));
			}
			fprintf(D_output_file, "\n");
			break;
	}
}

void D_print_ir(const IR ir) {
	for (int i = 0; i < ir.ops.ops_count; i++) {
		D_print_op(ir.ops.ops[i]);
	}
}
#endif


static uint64_t label_count = 0;


void go_in_scope(void) {
	curr_scope_depth++;
	curr_scope_path = srealloc(curr_scope_path, sizeof(*curr_scope_path)*curr_scope_depth);
	curr_scope_path[curr_scope_depth -1] = scope_count++;
}

void go_out_scope(void) {
	curr_scope_depth--;
	curr_scope_path = srealloc(curr_scope_path, sizeof(*curr_scope_path)*curr_scope_depth);
}

Flat_Type flatten_type(const Symbol_table symbols, const Node_Type type) {
	Flat_Type flat_type = {0};
	switch (type.type_type) {
		case type_primitive_type:
			flat_type.elements_count = 1;
			flat_type.elements = smalloc(sizeof(*flat_type.elements));
			flat_type.elements[0].type_type = flat_primitive_type;
			break;

		case type_ptr_type:
			Flat_Type pointed_type = flatten_type(symbols, *type.type_value.type_ptr_value);
			flat_type.elements_count = 1 + pointed_type.elements_count;
			flat_type.elements = smalloc(flat_type.elements_count * sizeof(*flat_type.elements));
			flat_type.elements[0].type_type = flat_ptr_type;
			memcpy(&flat_type.elements[1], pointed_type.elements, pointed_type.elements_count * sizeof(*pointed_type.elements));
			break;

		case type_array_type:
			Flat_Type array_element_type = flatten_type(symbols, *type.type_value.type_array_value->primitive_type);
			flat_type.elements_count = 1 + array_element_type.elements_count;
			flat_type.elements = smalloc(flat_type.elements_count * sizeof(*flat_type.elements));
			flat_type.elements[0].type_type = flat_array_type;
			flat_type.elements[0].type_value.flat_array_length = number_token_to_int(type.type_value.type_array_value->elements_count);
			memcpy(&flat_type.elements[1], array_element_type.elements, array_element_type.elements_count * sizeof(*array_element_type.elements));
			break;
		
		case type_func_type:
			flat_type.elements_count = 1;
			flat_type.elements = smalloc(sizeof(*flat_type.elements) * flat_type.elements_count);
			flat_type.elements[0].type_type = flat_func_type;
			flat_type.elements[0].type_value.flat_func_value = smalloc(sizeof(*flat_type.elements[0].type_value.flat_func_value));
			if (type.type_value.type_func_value->returns_value) {
				flat_type.elements[0].type_value.flat_func_value->returns_value = true;
				flat_type.elements[0].type_value.flat_func_value->return_type = flatten_type(symbols, type.type_value.type_func_value->return_type);
			} else {
				flat_type.elements[0].type_value.flat_func_value->returns_value = false;
			}

			flat_type.elements[0].type_value.flat_func_value->args_count = type.type_value.type_func_value->args_count;
			flat_type.elements[0].type_value.flat_func_value->args_type = smalloc(sizeof(*flat_type.elements[0].type_value.flat_func_value->args_type) * type.type_value.type_func_value->args_count);
			for (int i = 0; i < type.type_value.type_func_value->args_count; i++) {
				flat_type.elements[0].type_value.flat_func_value->args_type[i] = flatten_type(symbols, type.type_value.type_func_value->args_type[i]);
			}
			break;
	}
	return flat_type;
}

// atom must be a temp var or a variable
Flat_Type get_type_of_atom(const IR_Atom atom) {
	switch (atom.atom_type) {
		case atom_temp_var_type:
			return atom.atom_value.atom_temp_var_value.type;

		case atom_variable_type:
			return atom.atom_value.atom_variable_value.type;

		case atom_array_type:
			return atom.atom_value.atom_array_value.type;
		
		case atom_number_type:
			Flat_Type type;
			type.elements_count = 1;
			type.elements = smalloc(sizeof(*type.elements));	
			type.elements[0].type_type = flat_primitive_type;		
			return type;		
	}
	implementation_error("could not get the type of an atom\n");
	return (Flat_Type) {0};
}

int get_size_of_type(const Flat_Type type) {
	if (type.elements_count == 0) {
		return 0;
	}
	int size = 0;
	switch (type.elements[0].type_type) {
		case flat_primitive_type:
			size = U64_sz;
			break;

		case flat_ptr_type:
			size = PTR_sz;
			break;
		
		case flat_array_type:
			Flat_Type type_of_element;
			type_of_element.elements_count = type.elements_count - 1;
			type_of_element.elements = &type.elements[1];
			size = type.elements[0].type_value.flat_array_length * get_size_of_type(type_of_element);
			break;

		case flat_func_type:
			size = PTR_sz;
			break;
	}
	return size;
}

uint64_t get_atom_id(const IR_Atom atom) {
	uint64_t id;
	if (atom.atom_type == atom_variable_type) {
		id = atom.atom_value.atom_variable_value.id;
	} else if (atom.atom_type == atom_temp_var_type) {
		id = atom.atom_value.atom_temp_var_value.id;
	} else {
		implementation_error("can not get the ID of this atom");
	}
	return id;
}

void append_ops(Ops * dest, const Ops src) {
	int beg_len = dest->ops_count;
	dest->ops_count += src.ops_count;
	dest->ops = srealloc(dest->ops, sizeof(Op)*dest->ops_count);
	for (int i = 0; i < src.ops_count; i++) {
		dest->ops[beg_len + i] = src.ops[i];
	}
}

void append_op(Ops * dest, const Op src) {
	dest->ops_count += 1;
	dest->ops = srealloc(dest->ops, sizeof(Op)*dest->ops_count);
	dest->ops[dest->ops_count -1] = src;
}

Ops gen_ir_expr(const Node_Expresion expr, const Symbol_table symbols) {
	Ops ops = {0};
	Op op = {0};
	switch (expr.expresion_type) {
		case expresion_binary_operation_type:
			switch (expr.expresion_value.expresion_binary_operation_value->operation_type) {
				case binary_operation_sum_type:
					op.op_type = op_add_type;
					op.op_value.op_add_value = smalloc(sizeof(*op.op_value.op_add_value));
					op.op_value.op_add_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_add_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_add_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_add_value->lhs.atom_type = atom_number_type;
						op.op_value.op_add_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_add_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_add_value->rhs.atom_type = atom_number_type;
						op.op_value.op_add_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_add_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_sub_type:
					op.op_type = op_sub_type;
					op.op_value.op_sub_value = smalloc(sizeof(*op.op_value.op_sub_value));
					op.op_value.op_sub_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_sub_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_sub_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_sub_value->lhs.atom_type = atom_number_type;
						op.op_value.op_sub_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_sub_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_sub_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_sub_value->rhs.atom_type = atom_number_type;
						op.op_value.op_sub_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_sub_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_sub_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_mul_type:
					op.op_type = op_mul_type;
					op.op_value.op_mul_value = smalloc(sizeof(*op.op_value.op_mul_value));
					op.op_value.op_mul_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_mul_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_mul_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_mul_value->lhs.atom_type = atom_number_type;
						op.op_value.op_mul_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_mul_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_mul_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_mul_value->rhs.atom_type = atom_number_type;
						op.op_value.op_mul_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_mul_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_mul_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_div_type:
					op.op_type = op_div_type;
					op.op_value.op_div_value = smalloc(sizeof(*op.op_value.op_div_value));
					op.op_value.op_div_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_div_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_div_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_div_value->lhs.atom_type = atom_number_type;
						op.op_value.op_div_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_div_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_div_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_div_value->rhs.atom_type = atom_number_type;
						op.op_value.op_div_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_div_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_div_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_mod_type:
					op.op_type = op_mod_type;
					op.op_value.op_mod_value = smalloc(sizeof(*op.op_value.op_mod_value));
					op.op_value.op_mod_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_mod_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_mod_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_mod_value->lhs.atom_type = atom_number_type;
						op.op_value.op_mod_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_mod_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_mod_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_mod_value->rhs.atom_type = atom_number_type;
						op.op_value.op_mod_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_mod_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_mod_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_big_type:
					op.op_type = op_bigger_type;
					op.op_value.op_bigger_value = smalloc(sizeof(*op.op_value.op_bigger_value));
					op.op_value.op_bigger_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_bigger_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_bigger_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_bigger_value->lhs.atom_type = atom_number_type;
						op.op_value.op_bigger_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_bigger_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_bigger_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_bigger_value->rhs.atom_type = atom_number_type;
						op.op_value.op_bigger_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_bigger_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_bigger_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_les_type:
					op.op_type = op_smaller_type;
					op.op_value.op_smaller_value = smalloc(sizeof(*op.op_value.op_smaller_value));
					op.op_value.op_smaller_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_smaller_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_smaller_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_smaller_value->lhs.atom_type = atom_number_type;
						op.op_value.op_smaller_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_smaller_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_smaller_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_smaller_value->rhs.atom_type = atom_number_type;
						op.op_value.op_smaller_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_smaller_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_smaller_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_equ_type:
					op.op_type = op_equal_type;
					op.op_value.op_equal_value = smalloc(sizeof(*op.op_value.op_equal_value));
					op.op_value.op_equal_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_equal_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_equal_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						op.op_value.op_equal_value->lhs.atom_type = atom_number_type;
						op.op_value.op_equal_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_equal_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_equal_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_equal_value->rhs.atom_type = atom_number_type;
						op.op_value.op_equal_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_equal_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_equal_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;

				case binary_operation_access_type:
					op.op_type = op_access_type;
					op.op_value.op_access_value = smalloc(sizeof(*op.op_value.op_access_value));
					op.op_value.op_access_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_access_value->dest.atom_value.atom_temp_var_value.id = uid++;
					op.op_value.op_access_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					if (expr.expresion_value.expresion_binary_operation_value->left_side.expresion_type == expresion_number_type) {
						// FIX: this is probably wrong the type should not be a number but an array
						op.op_value.op_access_value->lhs.atom_type = atom_number_type;
						op.op_value.op_access_value->lhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->left_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->left_side, symbols);
						op.op_value.op_access_value->lhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->left_side));
						op.op_value.op_access_value->lhs.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (expr.expresion_value.expresion_binary_operation_value->right_side.expresion_type == expresion_number_type) {
						op.op_value.op_access_value->rhs.atom_type = atom_number_type;
						op.op_value.op_access_value->rhs.atom_value.atom_number_value = expr.expresion_value.expresion_binary_operation_value->right_side.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops tmp_ops = gen_ir_expr(expr.expresion_value.expresion_binary_operation_value->right_side, symbols);
						append_ops(&ops, tmp_ops);
						op.op_value.op_access_value->rhs.atom_type = atom_temp_var_type;
						op.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_binary_operation_value->right_side));
						op.op_value.op_access_value->rhs.atom_value.atom_temp_var_value.id = beg_uid;
					}
					break;
			}
			append_op(&ops, op);
			break;

		case expresion_unary_operation_type:
			switch (expr.expresion_value.expresion_unary_operation_value->operation_type) {
				case unary_operation_deref_type: {
					op.op_type = op_deref_type;
					op.op_value.op_deref_value = smalloc(sizeof(*op.op_value.op_deref_value));

					op.op_value.op_deref_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_deref_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					op.op_value.op_deref_value->dest.atom_value.atom_temp_var_value.id = uid++;

					if (expr.expresion_value.expresion_unary_operation_value->expresion.expresion_type == expresion_identifier_type) {
						op.op_value.op_deref_value->value.atom_type = atom_variable_type;
						op.op_value.op_deref_value->value.atom_value.atom_variable_value.name = expr.expresion_value.expresion_unary_operation_value->expresion.expresion_value.expresion_identifier_value;
						op.op_value.op_deref_value->value.atom_value.atom_variable_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_unary_operation_value->expresion));
						op.op_value.op_deref_value->value.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, expr.expresion_value.expresion_unary_operation_value->expresion.expresion_value.expresion_identifier_value).id;
						op.op_value.op_deref_value->value.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, expr.expresion_value.expresion_unary_operation_value->expresion.expresion_value.expresion_identifier_value).scope_idx == 0;
						op.op_value.op_deref_value->value.atom_value.atom_variable_value.is_function_defined = false;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_unary_operation_value->expresion, symbols);
						op.op_value.op_deref_value->value.atom_type = atom_temp_var_type;
						op.op_value.op_deref_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_unary_operation_value->expresion));
						op.op_value.op_deref_value->value.atom_value.atom_temp_var_value.id = beg_uid;
					}

					append_op(&ops, op);
					break;
				}

				case unary_operation_addr_type: {
					op.op_type = op_addr_type;
					op.op_value.op_addr_value = smalloc(sizeof(*op.op_value.op_addr_value));

					op.op_value.op_addr_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_addr_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
					op.op_value.op_addr_value->dest.atom_value.atom_temp_var_value.id = uid++;

					if (expr.expresion_value.expresion_unary_operation_value->expresion.expresion_type == expresion_identifier_type) {
						op.op_value.op_addr_value->var.atom_type = atom_variable_type;
						op.op_value.op_addr_value->var.atom_value.atom_variable_value.name = expr.expresion_value.expresion_unary_operation_value->expresion.expresion_value.expresion_identifier_value;
						op.op_value.op_addr_value->var.atom_value.atom_variable_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_unary_operation_value->expresion));
						op.op_value.op_addr_value->var.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, expr.expresion_value.expresion_unary_operation_value->expresion.expresion_value.expresion_identifier_value).id;
						op.op_value.op_addr_value->var.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, expr.expresion_value.expresion_unary_operation_value->expresion.expresion_value.expresion_identifier_value).scope_idx == 0;
						op.op_value.op_addr_value->var.atom_value.atom_variable_value.is_function_defined = false;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(expr.expresion_value.expresion_unary_operation_value->expresion, symbols);
						op.op_value.op_addr_value->var.atom_type = atom_temp_var_type;
						op.op_value.op_addr_value->var.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_unary_operation_value->expresion));
						op.op_value.op_addr_value->var.atom_value.atom_temp_var_value.id = beg_uid;
					}

					append_op(&ops, op);
					break;
				}
			}
			break;

		case expresion_identifier_type:
			op.op_type = op_mov_type;
			op.op_value.op_mov_value = smalloc(sizeof(*op.op_value.op_mov_value));

			op.op_value.op_mov_value->dest.atom_type = atom_temp_var_type;
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.id = uid++;
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_symbol_from_token(symbols, expr.expresion_value.expresion_identifier_value).type);

			op.op_value.op_mov_value->value.atom_type = atom_variable_type;
			op.op_value.op_mov_value->value.atom_value.atom_variable_value.name = expr.expresion_value.expresion_identifier_value;
			op.op_value.op_mov_value->value.atom_value.atom_variable_value.type = flatten_type(symbols, get_symbol_from_token(symbols, expr.expresion_value.expresion_identifier_value).type);
			op.op_value.op_mov_value->value.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, expr.expresion_value.expresion_identifier_value).id;
			op.op_value.op_mov_value->value.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, expr.expresion_value.expresion_identifier_value).scope_idx == 0;
			op.op_value.op_mov_value->value.atom_value.atom_variable_value.is_function_defined = get_symbol_from_token(symbols, expr.expresion_value.expresion_identifier_value).son_scope_idx != -1;

			append_op(&ops, op);
			break;

		case expresion_number_type:
			op.op_type = op_mov_type;

			op.op_value.op_mov_value = smalloc(sizeof(*op.op_value.op_mov_value));
			op.op_value.op_mov_value->dest.atom_type = atom_temp_var_type;
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.id = uid++;
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.type.elements_count = 1;
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.type.elements = smalloc(sizeof(*op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.type.elements));
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.type.elements[0].type_type = flat_primitive_type;

			op.op_value.op_mov_value->value.atom_type = atom_number_type;
			op.op_value.op_mov_value->value.atom_value.atom_number_value = expr.expresion_value.expresion_number_value;

			append_op(&ops, op);
			break;

		case expresion_array_type:
			op.op_type = op_mov_type;

			op.op_value.op_mov_value = smalloc(sizeof(*op.op_value.op_mov_value));
			op.op_value.op_mov_value->dest.atom_type = atom_temp_var_type;
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.id = uid++;
			op.op_value.op_mov_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));

			op.op_value.op_mov_value->value.atom_type = atom_array_type;
			op.op_value.op_mov_value->value.atom_value.atom_array_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr));
			op.op_value.op_mov_value->value.atom_value.atom_array_value.elements_count = expr.expresion_value.expresion_array_value->elements_count;
			op.op_value.op_mov_value->value.atom_value.atom_array_value.elements = smalloc(op.op_value.op_mov_value->value.atom_value.atom_array_value.elements_count * sizeof(IR_Atom));
			for (int i = 0; i < op.op_value.op_mov_value->value.atom_value.atom_array_value.elements_count; i++) {
				Node_Expresion element = expr.expresion_value.expresion_array_value->elements[i];
				IR_Atom ir_element;
				if (element.expresion_type == expresion_identifier_type) {
					ir_element.atom_type = atom_variable_type;
					ir_element.atom_value.atom_variable_value.name = element.expresion_value.expresion_identifier_value;
					ir_element.atom_value.atom_variable_value.type = flatten_type(symbols, get_symbol_from_token(symbols, element.expresion_value.expresion_identifier_value).type);
					ir_element.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, element.expresion_value.expresion_identifier_value).id;
					ir_element.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, element.expresion_value.expresion_identifier_value).scope_idx == 0;
					ir_element.atom_value.atom_variable_value.is_function_defined = false;
				} else {
					int beg_uid = uid;
					Ops element_ops = gen_ir_expr(element, symbols);
					append_ops(&ops, element_ops);
					ir_element.atom_type = atom_temp_var_type;
					ir_element.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, element));
					ir_element.atom_value.atom_temp_var_value.id = beg_uid;
				}
				op.op_value.op_mov_value->value.atom_value.atom_array_value.elements[i] = ir_element;
			}
			append_op(&ops, op);
			break;

		case expresion_func_call_type:
			op.op_type = op_fn_call_type;
			op.op_value.op_fn_call_value = smalloc(sizeof(*op.op_value.op_fn_call_value));

			Symbol fn_symbol = get_symbol_from_token(symbols, expr.expresion_value.expresion_func_call_value->func_name);
			Flat_Type fn_type = flatten_type(symbols, fn_symbol.type);

			op.op_value.op_fn_call_value->func.atom_type = atom_variable_type;
			op.op_value.op_fn_call_value->func.atom_value.atom_variable_value.name = expr.expresion_value.expresion_func_call_value->func_name;
			op.op_value.op_fn_call_value->func.atom_value.atom_variable_value.type = fn_type;
			op.op_value.op_fn_call_value->func.atom_value.atom_variable_value.id = fn_symbol.id;
			op.op_value.op_fn_call_value->func.atom_value.atom_variable_value.is_global = fn_symbol.scope_idx == 0;
			op.op_value.op_fn_call_value->func.atom_value.atom_variable_value.is_function_defined = fn_symbol.son_scope_idx != -1;

			op.op_value.op_fn_call_value->returns_val = fn_type.elements[0].type_value.flat_func_value->returns_value;
			if (fn_type.elements[0].type_value.flat_func_value->returns_value) {
				op.op_value.op_fn_call_value->return_val.atom_type = atom_temp_var_type;
				op.op_value.op_fn_call_value->return_val.atom_value.atom_temp_var_value.id = uid++;
				op.op_value.op_fn_call_value->return_val.atom_value.atom_temp_var_value.type = fn_type.elements[0].type_value.flat_func_value->return_type;
			}


			op.op_value.op_fn_call_value->args_count = expr.expresion_value.expresion_func_call_value->args_count;
			op.op_value.op_fn_call_value->args = smalloc(sizeof(*op.op_value.op_fn_call_value->args) * op.op_value.op_fn_call_value->args_count);
			for (int i = 0; i < expr.expresion_value.expresion_func_call_value->args_count; i++) {
				int beg_uid = uid;
				Ops arg_ops = gen_ir_expr(expr.expresion_value.expresion_func_call_value->args[i], symbols);
				op.op_value.op_fn_call_value->args[i].atom_type = atom_temp_var_type;
				op.op_value.op_fn_call_value->args[i].atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, expr.expresion_value.expresion_func_call_value->args[i]));
				op.op_value.op_fn_call_value->args[i].atom_value.atom_temp_var_value.id = beg_uid;
				append_ops(&ops, arg_ops);
			}

			append_op(&ops, op);
			break;

		default:
			implementation_error("this type of expresion is not implemented");
			break;
	}
	return ops;
}

Ops gen_ir_stmt(const Node_Statement stmt, const Symbol_table symbols) {
	Ops ops = {0};
	Op op = {0};
	switch (stmt.statement_type) {
		case var_declaration_type:
			Node_Var_declaration var_decl = stmt.statement_value.var_declaration;
			op.op_type = op_var_decl_type;
			op.op_value.op_var_decl_value = smalloc(sizeof(*op.op_value.op_var_decl_value));
			op.op_value.op_var_decl_value->var.atom_type = atom_variable_type;
			op.op_value.op_var_decl_value->var.atom_value.atom_variable_value.name = var_decl.var_name;
			op.op_value.op_var_decl_value->var.atom_value.atom_variable_value.type = flatten_type(symbols, var_decl.type);
			op.op_value.op_var_decl_value->var.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, var_decl.var_name).id;
			op.op_value.op_var_decl_value->var.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, var_decl.var_name).scope_idx == 0;
			op.op_value.op_var_decl_value->var.atom_value.atom_variable_value.is_function_defined = false;

			if (var_decl.value.expresion_type == expresion_number_type) {
				op.op_value.op_var_decl_value->value.atom_type = atom_number_type;
				op.op_value.op_var_decl_value->value.atom_value.atom_number_value = var_decl.value.expresion_value.expresion_number_value;
			} else if (var_decl.value.expresion_type == expresion_array_type) {
				op.op_value.op_var_decl_value->value.atom_type = atom_array_type;
				op.op_value.op_var_decl_value->value.atom_value.atom_array_value.type = flatten_type(symbols, var_decl.type);
				op.op_value.op_var_decl_value->value.atom_value.atom_array_value.elements_count = var_decl.value.expresion_value.expresion_array_value->elements_count;
				op.op_value.op_var_decl_value->value.atom_value.atom_array_value.elements = smalloc(op.op_value.op_var_decl_value->value.atom_value.atom_array_value.elements_count * sizeof(IR_Atom));
				for (int i = 0; i < op.op_value.op_var_decl_value->value.atom_value.atom_array_value.elements_count; i++) {
					op.op_value.op_var_decl_value->value.atom_value.atom_array_value.elements[i].atom_type = atom_temp_var_type;
					int beg_uid = uid;
					Ops element_ops = gen_ir_expr(var_decl.value.expresion_value.expresion_array_value->elements[i], symbols);
					append_ops(&ops, element_ops);
					op.op_value.op_var_decl_value->value.atom_value.atom_array_value.elements[i].atom_value.atom_temp_var_value.id = beg_uid;
					op.op_value.op_var_decl_value->value.atom_value.atom_array_value.elements[i].atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, var_decl.value.expresion_value.expresion_array_value->elements[i]));
				}
			} else {
				int beg_uid = uid;
				ops = gen_ir_expr(var_decl.value, symbols);
				op.op_value.op_var_decl_value->value.atom_type = atom_temp_var_type;
				op.op_value.op_var_decl_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, var_decl.type);
				op.op_value.op_var_decl_value->value.atom_value.atom_temp_var_value.id = beg_uid;
			}

			append_op(&ops, op);
			break;

		case exit_node_type:
			Node_Exit node_exit = stmt.statement_value.exit_node;
			op.op_type = op_exit_type;
			op.op_value.op_exit_value = smalloc(sizeof(*op.op_value.op_exit_value));

			if (node_exit.exit_code.expresion_type == expresion_number_type) {
				op.op_value.op_exit_value->value.atom_type = atom_number_type;
				op.op_value.op_exit_value->value.atom_value.atom_number_value = node_exit.exit_code.expresion_value.expresion_number_value;
			} else {
				int beg_uid = uid;
				ops = gen_ir_expr(node_exit.exit_code, symbols);
				op.op_value.op_exit_value->value.atom_type = atom_temp_var_type;
				op.op_value.op_exit_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, node_exit.exit_code));
				op.op_value.op_exit_value->value.atom_value.atom_temp_var_value.id = beg_uid;
			}

			append_op(&ops, op);
			break;

		case var_assignment_type:
			Node_Var_assignment node_asgn = stmt.statement_value.var_assignment;
			switch (node_asgn.destination.destination_type) {
				case assgn_dest_var_name_type: {
					op.op_type = op_mov_type;
					op.op_value.op_mov_value = smalloc(sizeof(*op.op_value.op_mov_value));
					op.op_value.op_mov_value->dest.atom_type = atom_variable_type;
					op.op_value.op_mov_value->dest.atom_value.atom_variable_value.name = node_asgn.destination.destination_value.var_name;
					op.op_value.op_mov_value->dest.atom_value.atom_variable_value.type = flatten_type(symbols, get_symbol_from_token(symbols, node_asgn.destination.destination_value.var_name).type);
					op.op_value.op_mov_value->dest.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, node_asgn.destination.destination_value.var_name).id;
					op.op_value.op_mov_value->dest.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, node_asgn.destination.destination_value.var_name).scope_idx == 0;
					op.op_value.op_mov_value->dest.atom_value.atom_variable_value.is_function_defined = false;

					if (node_asgn.value.expresion_type == expresion_number_type) {
						op.op_value.op_mov_value->value.atom_type = atom_number_type;
						op.op_value.op_mov_value->value.atom_value.atom_number_value = node_asgn.value.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(node_asgn.value, symbols);
						op.op_value.op_mov_value->value.atom_type = atom_temp_var_type;
						op.op_value.op_mov_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, node_asgn.value));
						op.op_value.op_mov_value->value.atom_value.atom_temp_var_value.id = beg_uid;
					}

					append_op(&ops, op);
					break;
				}

				case assgn_dest_deref_type: {
					op.op_type = op_store_type;
					op.op_value.op_store_value = smalloc(sizeof(*op.op_value.op_store_value));

					if (node_asgn.destination.destination_value.deref_expresion->expresion_type == expresion_identifier_type) {
						op.op_value.op_store_value->dest.atom_type = atom_variable_type;
						op.op_value.op_store_value->dest.atom_value.atom_variable_value.name = node_asgn.destination.destination_value.deref_expresion->expresion_value.expresion_identifier_value;
						op.op_value.op_store_value->dest.atom_value.atom_variable_value.type = flatten_type(symbols, get_symbol_from_token(symbols, node_asgn.destination.destination_value.deref_expresion->expresion_value.expresion_identifier_value).type);
						op.op_value.op_store_value->dest.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, node_asgn.destination.destination_value.deref_expresion->expresion_value.expresion_identifier_value).id;
						op.op_value.op_store_value->dest.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, node_asgn.destination.destination_value.deref_expresion->expresion_value.expresion_identifier_value).scope_idx == 0;
						op.op_value.op_store_value->dest.atom_value.atom_variable_value.is_function_defined = false;
					} else {
						int beg_uid = uid;
						ops = gen_ir_expr(*node_asgn.destination.destination_value.deref_expresion, symbols);
						op.op_value.op_store_value->dest.atom_type = atom_temp_var_type;
						op.op_value.op_store_value->dest.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, *node_asgn.destination.destination_value.deref_expresion));
						op.op_value.op_store_value->dest.atom_value.atom_temp_var_value.id = beg_uid;
					}

					if (node_asgn.value.expresion_type == expresion_number_type) {
						op.op_value.op_store_value->value.atom_type = atom_number_type;
						op.op_value.op_store_value->value.atom_value.atom_number_value = node_asgn.value.expresion_value.expresion_number_value;
					} else {
						int beg_uid = uid;
						Ops value_ops = gen_ir_expr(node_asgn.value, symbols);
						append_ops(&ops, value_ops);
						op.op_value.op_store_value->value.atom_type = atom_temp_var_type;
						op.op_value.op_store_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, node_asgn.value));
						op.op_value.op_store_value->value.atom_value.atom_temp_var_value.id = beg_uid;
					}

					append_op(&ops, op);
					break;
				}

				case assgn_dest_subscript_type: {
					op.op_type = op_store_type;
					op.op_value.op_store_value = smalloc(sizeof(*op.op_value.op_store_value));

					int beg_uid = uid;
					Ops value_ops = gen_ir_expr(node_asgn.value, symbols);
					append_ops(&ops, value_ops);
					op.op_value.op_store_value->value.atom_type = atom_temp_var_type;
					op.op_value.op_store_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, node_asgn.value));
					op.op_value.op_store_value->value.atom_value.atom_temp_var_value.id = beg_uid;

					Token asgn_array = node_asgn.destination.destination_value.array_name;
					Flat_Type asgn_array_type = flatten_type(symbols, get_symbol_from_token(symbols, asgn_array).type);
					Node_Expresion asgn_idx_expr = *node_asgn.destination.destination_value.index_expr;

					// calculate the offset into the array
					int asgn_idx_uid = uid;
					Ops idx_ops = gen_ir_expr(asgn_idx_expr, symbols);
					append_ops(&ops, idx_ops);
					Op asgn_offset;
					asgn_offset.op_type = op_mul_type;
					asgn_offset.op_value.op_mul_value = smalloc(sizeof(*asgn_offset.op_value.op_mul_value));

					int asgn_offset_id = uid;
					asgn_offset.op_value.op_mul_value->dest.atom_type = atom_temp_var_type;
					asgn_offset.op_value.op_mul_value->dest.atom_value.atom_temp_var_value.id = asgn_offset_id;
					asgn_offset.op_value.op_mul_value->dest.atom_value.atom_temp_var_value.type.elements_count = 1;
					asgn_offset.op_value.op_mul_value->dest.atom_value.atom_temp_var_value.type.elements = smalloc(sizeof(*asgn_offset.op_value.op_mul_value->dest.atom_value.atom_temp_var_value.type.elements));
					asgn_offset.op_value.op_mul_value->dest.atom_value.atom_temp_var_value.type.elements[0].type_type = flat_primitive_type;

					asgn_offset.op_value.op_mul_value->lhs.atom_type = atom_temp_var_type;
					asgn_offset.op_value.op_mul_value->lhs.atom_value.atom_temp_var_value.id = asgn_idx_uid;
					asgn_offset.op_value.op_mul_value->lhs.atom_value.atom_temp_var_value.type.elements_count = 1;
					asgn_offset.op_value.op_mul_value->lhs.atom_value.atom_temp_var_value.type.elements = smalloc(sizeof(*asgn_offset.op_value.op_mul_value->lhs.atom_value.atom_temp_var_value.type.elements));	
					asgn_offset.op_value.op_mul_value->lhs.atom_value.atom_temp_var_value.type.elements[0].type_type = flat_primitive_type;

					asgn_offset.op_value.op_mul_value->rhs.atom_type = atom_number_type;
					asgn_offset.op_value.op_mul_value->rhs.atom_value.atom_number_value = int_to_token(get_size_of_type(asgn_array_type)/asgn_array_type.elements[0].type_value.flat_array_length);

					append_op(&ops, asgn_offset);

					// add the offset to the address of the array
					Op array_addr;
					array_addr.op_type = op_addr_type;
					array_addr.op_value.op_addr_value = smalloc(sizeof(*array_addr.op_value.op_addr_value));

					int array_addr_id = ++uid;
					array_addr.op_value.op_addr_value->dest.atom_type = atom_temp_var_type;
					array_addr.op_value.op_addr_value->dest.atom_value.atom_temp_var_value.id = array_addr_id;
					Flat_Type asgn_array_addr_type;
					asgn_array_addr_type.elements_count = asgn_array_type.elements_count + 1;
					asgn_array_addr_type.elements = smalloc(sizeof(*asgn_array_addr_type.elements) * asgn_array_addr_type.elements_count);
					asgn_array_addr_type.elements[0].type_type = flat_ptr_type;
					memcpy(&asgn_array_addr_type.elements[1], asgn_array_type.elements, sizeof(*asgn_array_type.elements) * asgn_array_type.elements_count);
					array_addr.op_value.op_addr_value->dest.atom_value.atom_temp_var_value.type = asgn_array_addr_type;

					array_addr.op_value.op_addr_value->var.atom_type = atom_variable_type;
					array_addr.op_value.op_addr_value->var.atom_value.atom_variable_value.name = asgn_array;
					array_addr.op_value.op_addr_value->var.atom_value.atom_variable_value.type = asgn_array_type;
					array_addr.op_value.op_addr_value->var.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, asgn_array).id;
					array_addr.op_value.op_addr_value->var.atom_value.atom_variable_value.is_global = get_symbol_from_token(symbols, asgn_array).scope_idx == 0;
					array_addr.op_value.op_addr_value->var.atom_value.atom_variable_value.is_function_defined = false;

					append_op(&ops, array_addr);

					Op array_add;
					array_add.op_type = op_add_type;
					array_add.op_value.op_add_value = smalloc(sizeof(*array_add.op_value.op_add_value));

					int element_addr_id = ++uid;
					array_add.op_value.op_add_value->dest.atom_type = atom_temp_var_type;
					array_add.op_value.op_add_value->dest.atom_value.atom_temp_var_value.id = element_addr_id;
					array_add.op_value.op_add_value->dest.atom_value.atom_temp_var_value.type = asgn_array_addr_type;

					array_add.op_value.op_add_value->lhs.atom_type = atom_temp_var_type;
					array_add.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.id = array_addr_id;
					array_add.op_value.op_add_value->lhs.atom_value.atom_temp_var_value.type = asgn_array_addr_type;

					array_add.op_value.op_add_value->rhs.atom_type = atom_temp_var_type;
					array_add.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.id = asgn_offset_id;
					array_add.op_value.op_add_value->rhs.atom_value.atom_temp_var_value.type = get_type_of_atom(asgn_offset.op_value.op_mul_value->dest);
					append_op(&ops, array_add);

					// store the value in memory
					op.op_value.op_store_value->dest.atom_type = atom_temp_var_type;
					op.op_value.op_store_value->dest.atom_value.atom_temp_var_value.type = asgn_array_addr_type;
					op.op_value.op_store_value->dest.atom_value.atom_temp_var_value.id = element_addr_id;
					append_op(&ops, op);
					uid++;
					
					break;
				}
			}
			break;

		case scope_type:
			Node_Scope scope = stmt.statement_value.scope;
			go_in_scope();
			for (int i = 0; i < scope.statements_count; i++) {
				Ops scope_ops = gen_ir_stmt(scope.statements_node[i], symbols);
				append_ops(&ops, scope_ops);
			}
			go_out_scope();
			break;

		case if_type:
			Node_If node_if = stmt.statement_value.if_node;

			uint64_t if_label = label_count++;
			uint64_t else_label;

			op.op_type = op_jmpz_type;
			op.op_value.op_jmpz_value = smalloc(sizeof(*op.op_value.op_jmpz_value));
			op.op_value.op_jmpz_value->label_name = smalloc(64);
			sprintf(op.op_value.op_jmpz_value->label_name, "IF%lu", if_label);
			if (node_if.condition.expresion_type == expresion_number_type) {
				op.op_value.op_jmpz_value->condition.atom_type = atom_number_type;
				op.op_value.op_jmpz_value->condition.atom_value.atom_number_value = node_if.condition.expresion_value.expresion_number_value;
			} else {
				int beg_uid = uid;
				ops = gen_ir_expr(node_if.condition, symbols);
				op.op_value.op_jmpz_value->condition.atom_type = atom_temp_var_type;
				op.op_value.op_jmpz_value->condition.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, node_if.condition));
				op.op_value.op_jmpz_value->condition.atom_value.atom_temp_var_value.id = beg_uid;
			}
			append_op(&ops, op);

			go_in_scope();
			for (int i = 0; i < node_if.scope.statements_count; i++) {
				Ops scope_ops = gen_ir_stmt(node_if.scope.statements_node[i], symbols);
				append_ops(&ops, scope_ops);
			}
			go_out_scope();

			if (node_if.has_else_block) {
				else_label = label_count++;

				op.op_type = op_jmp_type;
				op.op_value.op_jmp_value = smalloc(sizeof(*op.op_value.op_jmp_value));
				op.op_value.op_jmp_value->label_name = smalloc(64);
				sprintf(op.op_value.op_jmp_value->label_name, "EL%lu", else_label);
				append_op(&ops, op);
			}

			op.op_type = op_label_type;
			op.op_value.op_label_value = smalloc(sizeof(*op.op_value.op_label_value));
			op.op_value.op_label_value->label_name = smalloc(64);
			sprintf(op.op_value.op_label_value->label_name, "IF%lu", if_label);
			append_op(&ops, op);

			if (node_if.has_else_block) {
				go_in_scope();
				for (int i = 0; i < node_if.else_block.statements_count; i++) {
					Ops scope_ops = gen_ir_stmt(node_if.else_block.statements_node[i], symbols);
					append_ops(&ops, scope_ops);
				}
				go_out_scope();

				op.op_type = op_label_type;
				op.op_value.op_label_value = smalloc(sizeof(*op.op_value.op_label_value));
				op.op_value.op_label_value->label_name = smalloc(64);
				sprintf(op.op_value.op_label_value->label_name, "EL%lu", else_label);
				append_op(&ops, op);
			}

			break;

		case print_type:
			Node_Print node_print = stmt.statement_value.print;
			op.op_type = op_print_type;
			op.op_value.op_print_value = smalloc(sizeof(*op.op_value.op_print_value));

			if (node_print.chr.expresion_type == expresion_number_type) {
				op.op_value.op_print_value->value.atom_type = atom_number_type;
				op.op_value.op_print_value->value.atom_value.atom_number_value = node_print.chr.expresion_value.expresion_number_value;
			} else {
				int beg_uid = uid;
				ops = gen_ir_expr(node_print.chr, symbols);
				op.op_value.op_print_value->value.atom_type = atom_temp_var_type;
				op.op_value.op_print_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, node_print.chr));
				op.op_value.op_print_value->value.atom_value.atom_temp_var_value.id = beg_uid;
			}

			append_op(&ops, op);
			break;

		case while_type:
			Node_While node_while = stmt.statement_value.while_node;

			uint64_t begin_label = label_count++;
			uint64_t end_label = label_count++;

			// define a label at the biginning of the loop
			op.op_type = op_label_type;
			op.op_value.op_label_value = smalloc(sizeof(*op.op_value.op_label_value));
			op.op_value.op_label_value->label_name = smalloc(64);
			sprintf(op.op_value.op_label_value->label_name, "WHB%lu", begin_label);
			append_op(&ops, op);

			// evalute the condition and skip the body of the while loop if it is false
			op.op_type = op_jmpz_type;
			op.op_value.op_jmpz_value = smalloc(sizeof(*op.op_value.op_jmpz_value));
			op.op_value.op_jmpz_value->label_name = smalloc(64);
			sprintf(op.op_value.op_jmpz_value->label_name, "WHE%lu", end_label);
			if (node_while.condition.expresion_type == expresion_number_type) {
				op.op_value.op_jmpz_value->condition.atom_type = atom_number_type;
				op.op_value.op_jmpz_value->condition.atom_value.atom_number_value = node_while.condition.expresion_value.expresion_number_value;
			} else {
				int beg_uid = uid;
				Ops expr_ops = gen_ir_expr(node_while.condition, symbols);
				append_ops(&ops, expr_ops);
				op.op_value.op_jmpz_value->condition.atom_type = atom_temp_var_type;
				op.op_value.op_jmpz_value->condition.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, node_while.condition));
				op.op_value.op_jmpz_value->condition.atom_value.atom_temp_var_value.id = beg_uid;
			}
			append_op(&ops, op);

			// the body of the while loop
			go_in_scope();
			for (int i = 0; i < node_while.scope.statements_count; i++) {
				Ops scope_ops = gen_ir_stmt(node_while.scope.statements_node[i], symbols);
				append_ops(&ops, scope_ops);
			}
			go_out_scope();

			// repeat the loop
			op.op_type = op_jmp_type;
			op.op_value.op_jmp_value = smalloc(sizeof(*op.op_value.op_jmp_value));
			op.op_value.op_jmp_value->label_name = smalloc(64);
			sprintf(op.op_value.op_jmp_value->label_name, "WHB%lu", begin_label);
			append_op(&ops, op);

			// the label to jump to if the condition is false
			op.op_type = op_label_type;
			op.op_value.op_label_value = smalloc(sizeof(*op.op_value.op_label_value));
			op.op_value.op_label_value->label_name = smalloc(64);
			sprintf(op.op_value.op_label_value->label_name, "WHE%lu", end_label);
			append_op(&ops, op);

			break;

		case func_def_type:
			Node_Func_def func_def = stmt.statement_value.func_def;

			op.op_type = op_fn_def_type;
			op.op_value.op_fn_def_value = smalloc(sizeof(*op.op_value.op_fn_def_value));

			op.op_value.op_fn_def_value->fn_name.atom_type = atom_variable_type;
			op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.name = func_def.name;
			op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.type = flatten_type(symbols, func_def.type);
			op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.id = get_symbol_from_token(symbols, func_def.name).id;
			op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.is_global = true;
			op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.is_function_defined = true;

			op.op_value.op_fn_def_value->ops = (Ops){0};
			go_in_scope();

			op.op_value.op_fn_def_value->args_count = func_def.type.type_value.type_func_value->args_count;
			op.op_value.op_fn_def_value->args = smalloc(sizeof(*op.op_value.op_fn_def_value->args) * func_def.type.type_value.type_func_value->args_count);
			for (int i = 0; i < func_def.type.type_value.type_func_value->args_count; i++) {
				op.op_value.op_fn_def_value->args[i].atom_type = atom_variable_type;
				op.op_value.op_fn_def_value->args[i].atom_value.atom_variable_value.name = func_def.type.type_value.type_func_value->args_name[i];
				op.op_value.op_fn_def_value->args[i].atom_value.atom_variable_value.type = flatten_type(symbols, func_def.type.type_value.type_func_value->args_type[i]);
				op.op_value.op_fn_def_value->args[i].atom_value.atom_variable_value.id = get_symbol_from_token(symbols, func_def.type.type_value.type_func_value->args_name[i]).id;
				op.op_value.op_fn_def_value->args[i].atom_value.atom_variable_value.is_global = false;
				op.op_value.op_fn_def_value->args[i].atom_value.atom_variable_value.is_function_defined = false;
			}

			op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.type.elements[0].type_value.flat_func_value->args_name = smalloc(sizeof(*op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.type.elements[0].type_value.flat_func_value->args_name) * func_def.type.type_value.type_func_value->args_count);
			for (int i = 0; i < func_def.type.type_value.type_func_value->args_count; i++) {
				op.op_value.op_fn_def_value->fn_name.atom_value.atom_variable_value.type.elements[0].type_value.flat_func_value->args_name[i] = op.op_value.op_fn_def_value->args[i];
			}

			for (int i = 0; i < func_def.scope.statements_count; i++) {
				Ops stmt_ops = gen_ir_stmt(func_def.scope.statements_node[i], symbols);
				append_ops(&op.op_value.op_fn_def_value->ops, stmt_ops);
			}
			go_out_scope();

			append_op(&ops, op);

			break;

		case return_type:
			Node_Return return_op = stmt.statement_value.return_node;

			op.op_type = op_return_type;
			op.op_value.op_return_value = smalloc(sizeof(*op.op_value.op_return_value));

			if (return_op.returns_value) {
				op.op_value.op_return_value->returns_value = true;
				if (return_op.ret_value.expresion_type == expresion_number_type) {
					op.op_value.op_return_value->value.atom_type = atom_number_type;
					op.op_value.op_return_value->value.atom_value.atom_number_value = return_op.ret_value.expresion_value.expresion_number_value;
				} else {
					int beg_uid = uid;
					ops = gen_ir_expr(return_op.ret_value, symbols);
					op.op_value.op_return_value->value.atom_type = atom_temp_var_type;
					op.op_value.op_return_value->value.atom_value.atom_temp_var_value.type = flatten_type(symbols, get_type_of_expresion(symbols, return_op.ret_value));
					op.op_value.op_return_value->value.atom_value.atom_temp_var_value.id = beg_uid;
				}
			} else {
				op.op_value.op_return_value->returns_value = false;
			}

			append_op(&ops, op);
			break;

		case expresion_stmt_type:
			ops = gen_ir_expr(stmt.statement_value.expresion_stmt, symbols);
			break;

	}
	return ops;
}


IR gen_ir(const Node_Program syntax, const Symbol_table symbols) {
	curr_scope_path = smalloc(sizeof(*curr_scope_path));
	curr_scope_path[0] = 0;
	curr_scope_depth = 1;
	scope_count = 1;

	IR ir;
	ir.ops.ops_count = 0;
	ir.ops.ops = NULL;
	for (int i = 0; i < syntax.statements_count; i++) {
		Node_Statement stmt = syntax.statements_node[i];
		Ops ops = gen_ir_stmt(stmt, symbols);
		append_ops(&ir.ops, ops);
	}
	return ir;
}

#endif
