#ifndef CHECKER_H_
#define CHECKER_H_

#include <stdint.h>

#include "errors.h"
#include "mlib.h"
#include "tokenizer.h"
#include "parser.h"


typedef struct Symbol {
	Token name;
	Node_Type type;
	int scope_idx;
	uint64_t id;
	int son_scope_idx; // only if the symbol comes from a funciton definition otherwise its value must be -1
} Symbol;

// array with all the scopes
typedef struct Symbol_table {
	int symbols_count;
	Symbol * symbols;
	int scopes_count;
	int * scopes_parents;
} Symbol_table;


bool is_checking_func_def = false;

int scope_count = 0;

int * curr_scope_path = NULL;
int curr_scope_depth = 0;

uint64_t uid = 0;


// returns if the 2 types are equal
static bool compare_2_types(const Node_Type type1, const Node_Type type2) {
	if (type1.type_type != type2.type_type) {
		return false;
	}

	switch (type1.type_type) {
		case type_primitive_type: {
			Token token_type1 = type1.type_value.type_primitive_value;
			Token token_type2 = type2.type_value.type_primitive_value;
			return compare_str_of_tokens(token_type1, token_type2);
		}

		case type_ptr_type: {
			Node_Type tmp_type1 = *type1.type_value.type_ptr_value;
			Node_Type tmp_type2 = *type2.type_value.type_ptr_value;
			return compare_2_types(tmp_type1, tmp_type2);
		}

		case type_array_type: {
			Node_Array_type tmp_type1 = *type1.type_value.type_array_value;
			Node_Array_type tmp_type2 = *type2.type_value.type_array_value;
			return compare_2_types(*tmp_type1.primitive_type, *tmp_type2.primitive_type) && compare_str_of_tokens(tmp_type1.elements_count, tmp_type2.elements_count);
		}

		case type_func_type: {
			Node_Func_type func_type1 = *type1.type_value.type_func_value;
			Node_Func_type func_type2 = *type2.type_value.type_func_value;
			if (func_type1.returns_value != func_type2.returns_value){
				return false;
			}
			if (func_type1.returns_value) {
				if (!compare_2_types(func_type1.return_type, func_type2.return_type)) {
					return false;
				}
			}
			if (func_type1.args_count != func_type2.args_count) {
				return false;
			}
			for (int i = 0; i < func_type1.args_count; i++) {
				if (!compare_2_types(func_type1.args_type[i], func_type2.args_type[i])) {
					return false;
				}
			}
			break;
		}
	}

	return true;
}

// returns the symbol associated with the token
// if it could not find it, it throws an error
static Symbol get_symbol_from_token(const Symbol_table symbols, const Token symbol) {
	for (int i = 0; i < symbols.symbols_count; i++) {
		if (compare_str_of_tokens(symbol, symbols.symbols[i].name)) {
			for (int j = 0; j < curr_scope_depth; j++) {
				if (symbols.symbols[i].scope_idx == curr_scope_path[j]) {
					return symbols.symbols[i];
				}
			}
		}
	}

	implementation_error("could not get the associated symbol from token in checker");
	// unreachable
	return (Symbol) {};
}

Token get_first_token_in_expr(const Node_Expresion expr) {
	Token tok;
	switch (expr.expresion_type) {
		case expresion_number_type:
			tok = expr.expresion_value.expresion_number_value;
			break;

		case expresion_identifier_type:
			tok = expr.expresion_value.expresion_identifier_value;
			break;

		case expresion_binary_operation_type:
			tok = get_first_token_in_expr(expr.expresion_value.expresion_binary_operation_value->left_side);
			break;

		case expresion_unary_operation_type:
			tok = get_first_token_in_expr(expr.expresion_value.expresion_unary_operation_value->expresion);
			break;

		case expresion_array_type:
			if (expr.expresion_value.expresion_array_value->elements_count == 0) {
				implementation_error("could not get the token of an array with 0 elements");
			}
			tok = get_first_token_in_expr(expr.expresion_value.expresion_array_value->elements[0]);
			break;

		case expresion_func_call_type:
			tok = expr.expresion_value.expresion_func_call_value->func_name;
			break;
	}
	return tok;
}

// returns the type of a given expresion
Node_Type get_type_of_expresion(const Symbol_table symbols, const Node_Expresion expresion) {
	switch (expresion.expresion_type) {
		case expresion_number_type: {
			Node_Type type;
			type.token.beginning = smalloc(4); // FIX: this leaks memory
			strcpy(type.token.beginning, "u64");
			type.token.length = 3;
			type.type_type = type_primitive_type;
			type.type_value.type_primitive_value = type.token;
			return type;
		}

		case expresion_identifier_type: {
			Token identifier = expresion.expresion_value.expresion_identifier_value;
			Symbol symbol = get_symbol_from_token(symbols, identifier);
			return symbol.type;
		}

		case expresion_unary_operation_type: {
			Node_Unary_Operation uni_operation = *expresion.expresion_value.expresion_unary_operation_value;
			Node_Expresion uni_expresion = uni_operation.expresion;
			Node_Type type;
			// if the operation is the address operator `&`, the returned type is a pointer to the type of the expression
			if (uni_operation.operation_type == unary_operation_addr_type) {
				type.token = NULL_TOKEN;
				type.type_type = type_ptr_type;
				type.type_value.type_ptr_value = smalloc(sizeof(*type.type_value.type_ptr_value)); // FIX: this leaks memory
				*type.type_value.type_ptr_value = get_type_of_expresion(symbols, uni_expresion);
			}
			// if the operation is the dereference operator `*`, the returned type is type the pointer holds
			else if (uni_operation.operation_type == unary_operation_deref_type) {
				type = *get_type_of_expresion(symbols, uni_expresion).type_value.type_ptr_value;
			}
			else {
				implementation_error("can not get type of expression unkown unary operator");
			}
			return type;
		}

		case expresion_binary_operation_type: {
			Node_Binary_Operation bin_operation = *expresion.expresion_value.expresion_binary_operation_value;
			Node_Expresion lhs_expr = bin_operation.left_side;
			Node_Expresion rhs_expr = bin_operation.right_side;
			Node_Type lhs_type = get_type_of_expresion(symbols, lhs_expr);
			Node_Type rhs_type = get_type_of_expresion(symbols, rhs_expr);
			// if any of the operands is a pointer throw an error
			if (lhs_type.type_type == type_ptr_type || rhs_type.type_type == type_ptr_type) {
				Token expr_token = get_first_token_in_expr(expresion);
				errorf("Line:%d, column:%d.  Error: can not operate with a pointer\n", expr_token.line_number, expr_token.column_number);
			}
			// if the operation is an array access
			if (bin_operation.operation_type == binary_operation_access_type) {
				if (lhs_type.type_type != type_array_type) {
					implementation_error("can only do an access operation on an array");
				}
				// return the type the array contains
				return *lhs_type.type_value.type_array_value->primitive_type;
			}
			// does not matter if its `lhs_type` or `rhs_type` 
			return lhs_type;
		}

		case expresion_array_type: {
			Node_Type type;
			type.token = NULL_TOKEN;
			type.type_type = type_array_type;
			type.type_value.type_array_value = smalloc(sizeof(*type.type_value.type_array_value));
			type.type_value.type_array_value->primitive_type = smalloc(sizeof(*type.type_value.type_array_value->primitive_type));
			*type.type_value.type_array_value->primitive_type = get_type_of_expresion(symbols, expresion.expresion_value.expresion_array_value->elements[0]);
			type.type_value.type_array_value->elements_count = int_to_token(expresion.expresion_value.expresion_array_value->elements_count);
			return type;
		}

		case expresion_func_call_type: {
			Node_Type func_type = get_symbol_from_token(symbols, expresion.expresion_value.expresion_func_call_value->func_name).type;
			Node_Type func_return_type = func_type.type_value.type_func_value->return_type;
			return func_return_type;
		}
	}
	implementation_error("unkown type of expresion while trying to get its type");
	return (Node_Type) {};
}

// checks if the token is defined in the current scope
static bool is_var_in_var_list(const Symbol_table symbols, const Token variable) {
	for (int i = 0; i < symbols.symbols_count; i++) {
		if (compare_str_of_tokens(variable, symbols.symbols[i].name)) {
			for (int j = 0; j < curr_scope_depth; j++) {
				if (symbols.symbols[i].scope_idx == curr_scope_path[j]) {
					return true;
				}
			}
		}
	}

	return false;
}

// checks if there is some undeclared var in the expresion, if so it throws an error
static bool is_expresion_valid(const Symbol_table symbols, const Node_Expresion expresion) {
	switch (expresion.expresion_type) {
		case expresion_number_type:
			// does not need to check the number
			break;

		case expresion_identifier_type:
			Token variable = expresion.expresion_value.expresion_identifier_value;
			if (!is_var_in_var_list(symbols, variable)) {
				errorf("Line:%d, column:%d.  Error: undeclared variable used\n", variable.line_number, variable.column_number);
			}
			break;

		case expresion_binary_operation_type:
			Node_Expresion lhs_expr = expresion.expresion_value.expresion_binary_operation_value->left_side;
			Node_Expresion rhs_expr = expresion.expresion_value.expresion_binary_operation_value->right_side;
			Node_Binary_Operation bin_operation = *expresion.expresion_value.expresion_binary_operation_value;
			is_expresion_valid(symbols, lhs_expr);
			is_expresion_valid(symbols, rhs_expr);
			Node_Type lhs_type = get_type_of_expresion(symbols, lhs_expr);
			Node_Type rhs_type = get_type_of_expresion(symbols, rhs_expr);
			if (bin_operation.operation_type == binary_operation_access_type) {
				// the type for the left side has to be an array and for the right side an 'u64'
				if (!(lhs_type.type_type == type_array_type && rhs_type.type_type == type_primitive_type && compare_token_to_string(rhs_type.token, "u64"))) {
					Token idx_tok = get_first_token_in_expr(rhs_expr);
					errorf("Line:%d, column:%d.  Error: can only access an array with an integer index\n", idx_tok.line_number, idx_tok.column_number);
				}
			}
			if (bin_operation.operation_type == binary_operation_sum_type || bin_operation.operation_type == binary_operation_sub_type || bin_operation.operation_type == binary_operation_mul_type || bin_operation.operation_type == binary_operation_div_type || bin_operation.operation_type == binary_operation_mod_type || bin_operation.operation_type == binary_operation_big_type || bin_operation.operation_type == binary_operation_les_type) {
				// can not do these operations with arrays
				if (lhs_type.type_type == type_array_type || rhs_type.type_type == type_array_type) {
					Token left_token = get_first_token_in_expr(lhs_expr);
					errorf("Line:%d, column:%d.  Error: this operation is disallowed with an array\n", left_token.line_number, left_token.column_number);
				}
			}
			if (lhs_type.type_type == type_func_type || rhs_type.type_type == type_func_type) {
				// can not operate with functions
				Token left_token = get_first_token_in_expr(lhs_expr);
				errorf("Line:%d, column:%d.  Error: can not operate with functions\n", left_token.line_number, left_token.column_number);
			}
			break;

		case expresion_unary_operation_type:
			Node_Unary_Operation uni_operation = *expresion.expresion_value.expresion_unary_operation_value;
			is_expresion_valid(symbols, uni_operation.expresion);
			if (uni_operation.operation_type == unary_operation_addr_type) {
				// can only get the address of a variable
				if (uni_operation.expresion.expresion_type != expresion_identifier_type) {
					Token expr_token = get_first_token_in_expr(expresion);
					errorf("Line:%d, column:%d.  Error: can only take the address of a variable\n", expr_token.line_number, expr_token.column_number);
				}
			}
			else if (uni_operation.operation_type == unary_operation_deref_type) {
				// can only dereference a pointer
				if (get_type_of_expresion(symbols, uni_operation.expresion).type_type != type_ptr_type) {
					Token expr_token = get_first_token_in_expr(expresion);
					errorf("Line:%d, column:%d.  Error: can only dereference a pointer\n", expr_token.line_number, expr_token.column_number);
				}
			}
			else {
				implementation_error("unkown type of unary operation while checking");
			}
			break;

		case expresion_array_type:
			Node_Array array = *expresion.expresion_value.expresion_array_value;
			if (array.elements_count == 0) {
				Token array_token = get_first_token_in_expr(expresion);
				errorf("Line:%d, column:%d.  Error: can not have an empty array in expresion\n", array_token.line_number, array_token.column_number);
				return false;
			}

			// check that every expresion inside the array is valid
			for (int i = 0; i < array.elements_count; i++) {
				if (!is_expresion_valid(symbols, array.elements[i])) {
					return false;
				}
			}
			// also check that every expression inside has the same type
			const Node_Type expected_type = get_type_of_expresion(symbols, array.elements[0]); 
			for (int i = 0; i < array.elements_count; i++) {
				Node_Type sub_expresion_type = get_type_of_expresion(symbols, array.elements[i]);
				if (!compare_2_types(expected_type, sub_expresion_type)) {
					errorf("Line:%d, column:%d.  Error: the elements inside the array does not have the same type\n", sub_expresion_type.token.line_number, sub_expresion_type.token.column_number);
				}
			}
			break;
		
		case expresion_func_call_type:
			Node_Func_call func_call = *expresion.expresion_value.expresion_func_call_value;
			if (!is_var_in_var_list(symbols, func_call.func_name)) {
				errorf("Line:%d, column:%d.  Error: undeclared function \"%t\" used\n", func_call.func_name.line_number, func_call.func_name.column_number, func_call.func_name);
			}
			Node_Func_type func_type = *get_symbol_from_token(symbols, func_call.func_name).type.type_value.type_func_value;
			if (func_call.args_count != func_type.args_count) {
				errorf("Line:%d, column:%d.  Error: expected %d arguments in function call but got %d\n", func_call.func_name.line_number, func_call.func_name.column_number, func_type.args_count, func_call.args_count);
			}
			for (int i = 0; i < func_call.args_count; i++) {
				is_expresion_valid(symbols, func_call.args[i]);
				// check that the argument passed matches the type defined in the function definition
				Node_Type arg_type = get_type_of_expresion(symbols, func_call.args[i]);
				if (!compare_2_types(func_type.args_type[i], arg_type)) {
					// FIX: allow errorf() to print types in a nice way, so it would be like:
					//      errorf("Line:%d, column:%d.  Error: arg %d has type %T but expected type %T\n", ...);
					errorf("Line:%d, column:%d.  Error: arg %d does not match the type expected defined in the function \"%t\" declaration\n", func_call.func_name.line_number, func_call.func_name.column_number, i + 1, func_call.func_name);
				}
			}
			break;

	}
	return true;
}

// append a variable to the array of variables in the last scope
static void append_var_to_var_list(Symbol_table * symbols, const Symbol symbol) {
	symbols->symbols_count++;
	symbols->symbols = srealloc(symbols->symbols, sizeof(*symbols->symbols)*symbols->symbols_count);
	symbols->symbols[symbols->symbols_count -1] = symbol;
}

// create a new empty scope and append it to the end of array of scopes
static void create_scope(Symbol_table * symbols) {
	symbols->scopes_count++;
	symbols->scopes_parents = srealloc(symbols->scopes_parents, symbols->scopes_count*sizeof(*symbols->scopes_parents));
	symbols->scopes_parents[symbols->scopes_count -1] = curr_scope_path[curr_scope_depth -1];

	curr_scope_depth++;
	curr_scope_path = srealloc(curr_scope_path, sizeof(*curr_scope_path)*curr_scope_depth);
	curr_scope_path[curr_scope_depth -1] = scope_count++;
}

// remove the last scope from the array of scopes 
static void remove_scope(void) {
	curr_scope_depth--;
	curr_scope_path = srealloc(curr_scope_path, sizeof(*curr_scope_path)*curr_scope_depth);
}

// free the memory of the scopes
void free_symbol_table(Symbol_table symbols) {
	free(symbols.symbols);
	free(symbols.scopes_parents);
}

// get the last associated var to the current scope
Token get_scope_associated_var(const Symbol_table symbols, int curr_scope_idx) {
	if (curr_scope_idx == 0) {
		return NULL_TOKEN;
	}
	int last_no_global_scope = curr_scope_idx;
	while (symbols.scopes_parents[last_no_global_scope] != 0) {
		last_no_global_scope = symbols.scopes_parents[last_no_global_scope];
	}
	for (int i = 0; i < symbols.symbols_count; i++) {
		if (symbols.symbols[i].son_scope_idx == last_no_global_scope) {
			return symbols.symbols[i].name;
		}
	}
	implementation_error("could not get the associated symbol of the current scope");
	return NULL_TOKEN;
}

// check if a statement is valid, if it is not, report it and halt
void check_statement(Symbol_table * variables, const Node_Statement stmt) {
	int curr_scope_idx = curr_scope_path[curr_scope_depth -1];
	switch (stmt.statement_type) {
		case var_declaration_type: {
			// check that the expresion in the statement is valid
			Node_Expresion expresion = stmt.statement_value.var_declaration.value;
			is_expresion_valid(*variables, expresion);

			// check that when declaring a var there isnt another var with the same name
			Symbol variable = {
				.name=stmt.statement_value.var_declaration.var_name,
				.type=stmt.statement_value.var_declaration.type,
				.scope_idx=curr_scope_path[curr_scope_depth -1],
				.id=uid++,
				.son_scope_idx=-1
			};
			if (is_var_in_var_list(*variables, variable.name)) {
				const Token previous_var = get_symbol_from_token(*variables, variable.name).name;
				errorf("Line:%d, column:%d.  Error: variable \"%t\" already declared in line:%d, column:%d.\n", variable.name.line_number, variable.name.column_number, variable.name, previous_var.line_number, previous_var.column_number);
			}
			else {
				append_var_to_var_list(variables, variable);
			}

			// check that the types of the declaration are valid with the ones of the expresion
			if (!compare_2_types(variable.type, get_type_of_expresion(*variables, expresion))) {
				errorf("Line:%d, column:%d.  Error: the type in variable declaration does not match the expression type.\n", variable.name.line_number, variable.name.column_number);
			}
			break;
		}

		case exit_node_type: {
			Node_Expresion expresion = stmt.statement_value.exit_node.exit_code;
			is_expresion_valid(*variables, expresion);
			Node_Type expr_type = get_type_of_expresion(*variables, expresion);
			if (expr_type.type_type != type_primitive_type) {
				Token expr_token = get_first_token_in_expr(expresion);
				errorf("Line:%d, column:%d.  Error: 'exit' only accepts integer values.\n", expr_token.line_number, expr_token.column_number);
			}
			break;
		}

		case print_type: {
			Node_Expresion expresion = stmt.statement_value.print.chr;
			is_expresion_valid(*variables, expresion);
			Node_Type expr_type = get_type_of_expresion(*variables, expresion);
			if (expr_type.type_type != type_primitive_type) {
				Token expr_token = get_first_token_in_expr(expresion);
				errorf("Line:%d, column:%d.  Error: 'print' only accepts integer values.\n", expr_token.line_number, expr_token.column_number);
			}
			break;
		}

		case var_assignment_type: {
			Node_Var_assignment var_assgn = stmt.statement_value.var_assignment;
			// check that the source expresion is valid
			Node_Expresion expresion = var_assgn.value;
			is_expresion_valid(*variables, expresion);
			Node_Type expr_type = get_type_of_expresion(*variables, expresion);
			switch (var_assgn.destination.destination_type) {
				case assgn_dest_var_name_type:
					// check that when assigning to the var there is not another var with the same name
					Token variable = var_assgn.destination.destination_value.var_name;
					if (!is_var_in_var_list(*variables, variable)) {
						errorf("Line:%d, column:%d.  Error: can not assign to a variable that has not been declared before.\n", variable.line_number, variable.column_number);
					}
					// check that the types of the variable and the expression match
					Node_Type var_type = get_symbol_from_token(*variables, variable).type;
					if (!compare_2_types(var_type, expr_type)) {
						errorf("Line:%d, column:%d.  Error: the type of the expression and the variable does not match.\n", variable.line_number, variable.column_number);
					}
					break;

				case assgn_dest_deref_type:
					// check that the destination expresion is valid
					Node_Expresion dest_expresion = *var_assgn.destination.destination_value.deref_expresion;
					is_expresion_valid(*variables, dest_expresion);
					// check that the types of the destination and the expression match
					Node_Type dest_type = get_type_of_expresion(*variables, dest_expresion);
					if (dest_type.type_type != type_ptr_type) {
						Token dest_token = get_first_token_in_expr(dest_expresion);
						errorf("Line:%d, column:%d.  Error: destination in pointer assignment has to be a pointer.\n", dest_token.line_number, dest_token.column_number);
					}
					if (!compare_2_types(*dest_type.type_value.type_ptr_value, expr_type)) {
						Token dest_token = get_first_token_in_expr(dest_expresion);
						errorf("Line:%d, column:%d.  Error: the type of the right expression and the left expression does not match in assignment.\n", dest_token.line_number, dest_token.column_number);
					}
					break;
				
				case assgn_dest_subscript_type:
					// check that the array variable has been declared before
					Token array = var_assgn.destination.destination_value.array_name;
					if (!is_var_in_var_list(*variables, array)) {
						errorf("Line:%d, column:%d.  Error: variable has not been declared before.\n", array.line_number, array.column_number);
					}
					// check that the variable is actually an array
					Node_Type array_type = get_symbol_from_token(*variables, array).type;
					if (array_type.type_type != type_array_type) {
						errorf("Line:%d, column:%d.  Error: the variable is not an array.\n", array.line_number, array.column_number);						
					}
					// check that the index expression is valid
					Node_Expresion index_expr = *var_assgn.destination.destination_value.index_expr;
					is_expresion_valid(*variables, index_expr);
					// check that the types of the destination and the expression match
					if (!compare_2_types(*array_type.type_value.type_array_value->primitive_type, expr_type)) {
						errorf("Line:%d, column:%d.  Error: the type of the right expression and the left expression does not match in assignment.\n", array.line_number, array.column_number);						
					}
					break;
			}
			break;
		}

		case scope_type: {
			create_scope(variables);
			for (int i = 0; i < stmt.statement_value.scope.statements_count; i++) {
				check_statement(variables, stmt.statement_value.scope.statements_node[i]);
			}
			remove_scope();
			break;
		}

		case if_type: {
			Node_Expresion condition = stmt.statement_value.if_node.condition;
			is_expresion_valid(*variables, condition);
			Node_Type condition_type = get_type_of_expresion(*variables, condition);
			if (condition_type.type_type != type_primitive_type && condition_type.type_type != type_ptr_type) {
				Token condition_token = get_first_token_in_expr(condition);
				errorf("Line:%d, column:%d.  Error: only an integer-like value can be checked for trueness.\n", condition_token.line_number, condition_token.column_number);
			}

			Symbol_table * scope_vars = variables;
			create_scope(scope_vars);
			for (int i = 0; i < stmt.statement_value.if_node.scope.statements_count; i++) {
				check_statement(scope_vars, stmt.statement_value.if_node.scope.statements_node[i]);
			}
			remove_scope();
			if (stmt.statement_value.if_node.has_else_block) {
				create_scope(scope_vars);
				for (int i = 0; i < stmt.statement_value.if_node.else_block.statements_count; i++) {
					check_statement(scope_vars, stmt.statement_value.if_node.else_block.statements_node[i]);
				}
				remove_scope();
			}
			break;
		}

		case while_type: {
			Node_Expresion condition = stmt.statement_value.while_node.condition;
			is_expresion_valid(*variables, condition);
			Node_Type condition_type = get_type_of_expresion(*variables, condition);
			if (condition_type.type_type != type_primitive_type && condition_type.type_type != type_ptr_type) {
				Token condition_token = get_first_token_in_expr(condition);
				errorf("Line:%d, column:%d.  Error: only an integer-like value can be checked for trueness.\n", condition_token.line_number, condition_token.column_number);
			}

			create_scope(variables);
			for (int i = 0; i < stmt.statement_value.while_node.scope.statements_count; i++) {
				check_statement(variables, stmt.statement_value.while_node.scope.statements_node[i]);
			}
			remove_scope();
			break;
		}

		case func_def_type: {
			Symbol func = {
				.name=stmt.statement_value.func_def.name,
				.type=stmt.statement_value.func_def.type,
				.scope_idx=curr_scope_path[curr_scope_depth -1],
				.id=uid++
			};
			if (curr_scope_depth > 1) {
				errorf("Line:%d, column:%d.  Error: can only declare a function in the global scope.\n", func.name.line_number, func.name.column_number);
			}
			create_scope(variables);
			func.son_scope_idx = curr_scope_path[curr_scope_depth -1];
			if (is_var_in_var_list(*variables, func.name)) {
				const Token previous_var = get_symbol_from_token(*variables, func.name).name;
				errorf("Line:%d, column:%d.  Error: symbol \"%t\" already declared in line:%d, column:%d.\n", func.name.line_number, func.name.column_number, func.name, previous_var.line_number, previous_var.column_number);
			}
			else {
				append_var_to_var_list(variables, func);
			}
			for (int i = 0; i < stmt.statement_value.func_def.type.type_value.type_func_value->args_count; i++) {
				Symbol arg = {
					.name=stmt.statement_value.func_def.type.type_value.type_func_value->args_name[i],
					.type=stmt.statement_value.func_def.type.type_value.type_func_value->args_type[i],
					.scope_idx=curr_scope_path[curr_scope_depth -1],
					.id=uid++,
					.son_scope_idx=-1
				};
				if (is_var_in_var_list(*variables, arg.name)) {
					const Token previous_sym = get_symbol_from_token(*variables, arg.name).name;
					errorf("Line:%d, column:%d.  Error: symbol with name \"%t\" already declared in line:%d, column:%d.\n", arg.name.line_number, arg.name.column_number, arg.name, previous_sym.line_number, previous_sym.column_number);
				}
				append_var_to_var_list(variables, arg);
			}
			is_checking_func_def = true;
			for (int i = 0; i < stmt.statement_value.func_def.scope.statements_count; i++) {
				check_statement(variables, stmt.statement_value.func_def.scope.statements_node[i]);
			}
			is_checking_func_def = false;
			remove_scope();
			break;
		}

		case return_type: {
			Node_Return return_node = stmt.statement_value.return_node;
			if (!is_checking_func_def) {
				errorf("Line:%d, column:%d.  Error: can only return from inside a function.\n", return_node.return_token.line_number, return_node.return_token.column_number);
			}
			if (return_node.returns_value) {
				is_expresion_valid(*variables, return_node.ret_value);
			}

			Node_Type current_func_type = get_symbol_from_token(*variables, get_scope_associated_var(*variables, curr_scope_idx)).type;
			bool types_match = true;
			if (current_func_type.type_value.type_func_value->returns_value != return_node.returns_value) {
				types_match = false;
			}
			if (types_match && return_node.returns_value) {
				types_match = compare_2_types(get_type_of_expresion(*variables, return_node.ret_value), current_func_type.type_value.type_func_value->return_type);
			}
			if (!types_match) {
				errorf("Line:%d, column:%d.  Error: the returned type does not match the expected type to be returned.\n", return_node.return_token.line_number, return_node.return_token.column_number);
			}
			break;
		}

		case expresion_stmt_type: {
			Node_Expresion expresion = stmt.statement_value.expresion_stmt;
			is_expresion_valid(*variables, expresion);
			break;
		}
	}
}


// checks if the program follows the grammar rules and the language specifications
Symbol_table check_program(Node_Program program) {
	curr_scope_path = smalloc(sizeof(*curr_scope_path));
	curr_scope_path[0] = 0;
	curr_scope_depth++;
	scope_count++;

	Symbol_table symbols = {0};
	symbols.scopes_count = 1;
	symbols.scopes_parents = smalloc(sizeof(*symbols.scopes_parents));
	symbols.scopes_parents[0] = 0;

	// check each statement correctness
	for (int i = 0; i < program.statements_count; i++) {
		Node_Statement statement = program.statements_node[i];
		check_statement(&symbols, statement);
	}
	free(curr_scope_path);
	return symbols;
}

#endif
