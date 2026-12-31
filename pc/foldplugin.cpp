// pc/foldplugin.cpp: plugin for g++. Groups float products as the SN compiler (gcc 2.95.3 with -ffast-math) does,
// because the grouping decides the last bit. Found by compiling small functions with that compiler. It worked on the
// expressions as they stand in the source, before anything is inlined, and so does this (PLUGIN_PRE_GENERICIZE). C is a
// constant, everything rounded to float after each step:
//   x / C          ->  x * (1 / C)
//   (x * C) * y    ->  x * (C * y)       with y a constant too: x * (C * C2)
//   x * (y * C)    ->  (x * C) * y
//   p * (t ? a : b) -> t ? p * a : p * b, then the rules above; the same for /
// Sums stay as they are written. One rule of its back end is not here because it depends on the surroundings: (a + 1) *
// b -> a * b + b if the 1 is not needed elsewhere (option list prints the places). x / y stays a division if the
// constant only appears by inlining (that is why -freciprocal-math is the wrong switch).
#if !defined(GTA_LCS) && !defined(GTA_VCS)
#error \
	"which game? cmake/Game.cmake compiles this with a command of its own, that add_compile_definitions does not reach"
#endif
#ifdef GTA_VCS
// Arguments of a call are calculated from left to right, as on the PS2 (`CVector(random, random, random)`: x comes
// first). C++ leaves this open: g++ takes them from right to left on x86 and from left to right on ARM64, so the three
// programs shot in different directions. CALL_EXPR_ORDERED_ARGS is what g++ itself sets for CVector{ a, b, c }.
#endif /* GTA_VCS */
#include "gcc-plugin.h"
#include "plugin-version.h"
#include "tree.h"
#include "cp/cp-tree.h"
#include "fold-const.h"
#include "real.h"
#include "gimple-expr.h"
#include "gimplify.h"
#include "stringpool.h"
#include "tree-iterator.h"
int plugin_is_GPL_compatible;
static int changed;
static bool talk, list;

static tree
strip(tree t)
{
	while ((CONVERT_EXPR_P(t) || TREE_CODE(t) == NON_LVALUE_EXPR || location_wrapper_p(t)) &&
		TYPE_MAIN_VARIANT(TREE_TYPE(t)) == TYPE_MAIN_VARIANT(TREE_TYPE(TREE_OPERAND(t, 0))))
		t = TREE_OPERAND(t, 0);
	return t;
}
// the value of a constant expression: literals, const variables with a constant value, whole numbers turned into float,
// and what is calculated from them; nil otherwise
static tree quotient(tree type, tree a, tree b);
static tree
value(tree t, int depth = 0)
{
	t = strip(t);
	tree type = TREE_TYPE(t);
	if (depth > 20 || !type)
		return NULL_TREE;
	if (TREE_CODE(t) == REAL_CST)
		return t;
	if (!SCALAR_FLOAT_TYPE_P(type))
		return NULL_TREE;
	if (VAR_P(t) && TREE_READONLY(t) && !TREE_THIS_VOLATILE(t) && DECL_INITIAL(t) &&
		DECL_INITIAL(t) != error_mark_node) {
		tree v = value(DECL_INITIAL(t), depth + 1);
		return v ? fold_convert(TYPE_MAIN_VARIANT(type), v) : NULL_TREE;
	}
	if (TREE_CODE(t) == FLOAT_EXPR) {
		tree i = maybe_constant_value(TREE_OPERAND(t, 0));
		STRIP_NOPS(i);
		if (TREE_CODE(i) != INTEGER_CST)
			return NULL_TREE;
		tree r = fold_convert(type, i);
		return TREE_CODE(r) == REAL_CST ? r : NULL_TREE;
	}
	if (CONVERT_EXPR_P(t) || TREE_CODE(t) == NEGATE_EXPR) {
		tree v = value(TREE_OPERAND(t, 0), depth + 1);
		if (!v)
			return NULL_TREE;
		tree r = TREE_CODE(t) == NEGATE_EXPR ? fold_unary(NEGATE_EXPR, type, v) : fold_convert(type, v);
		return r && TREE_CODE(r) == REAL_CST ? r : NULL_TREE;
	}
	if (TREE_CODE(t) == PLUS_EXPR || TREE_CODE(t) == MINUS_EXPR || TREE_CODE(t) == MULT_EXPR ||
		TREE_CODE(t) == RDIV_EXPR) {
		tree a = value(TREE_OPERAND(t, 0), depth + 1), b = a ? value(TREE_OPERAND(t, 1), depth + 1) : NULL_TREE;
		if (!b)
			return NULL_TREE;
		tree r = TREE_CODE(t) == RDIV_EXPR ? quotient(type, a, b) : const_binop(TREE_CODE(t), type, a, b);
		return r && TREE_CODE(r) == REAL_CST ? r : NULL_TREE;
	}
	return NULL_TREE;
}
static tree
quotient(tree type, tree a, tree b)
{
	if (real_zerop(b))
		return NULL_TREE;
	tree r = const_binop(RDIV_EXPR, type, build_real(type, dconst1), b);
	return r && TREE_CODE(r) == REAL_CST ? const_binop(MULT_EXPR, type, a, r) : NULL_TREE;
} // 730 / 3.1 is 730 * (1 / 3.1) there
static bool
isConst(tree t)
{
	return value(t) != NULL_TREE;
}
static bool
isProduct(tree t, tree type)
{
	t = strip(t);
	return TREE_CODE(t) == MULT_EXPR && TYPE_MAIN_VARIANT(TREE_TYPE(t)) == TYPE_MAIN_VARIANT(type);
}
static tree combine(location_t loc, tree_code code, tree type, tree a, tree b, int depth = 0, int whole = 0);
static tree again(tree t);
static bool
isTwo(tree t)
{
	REAL_VALUE_TYPE two;
	real_from_integer(&two, VOIDmode, 2, SIGNED);
	return real_equal(TREE_REAL_CST_PTR(t), &two);
}
static tree
product(location_t loc, tree type, tree a, tree b)
{
	return build2_loc(loc, MULT_EXPR, type, a, b);
}
// x * C: the parts
static bool
split(tree t, tree type, tree *var, tree *con)
{
	if (!isProduct(t, type))
		return false;
	t = strip(t);
	if (isConst(TREE_OPERAND(t, 0)) == isConst(TREE_OPERAND(t, 1)))
		return false;
	int c = isConst(TREE_OPERAND(t, 0)) ? 0 : 1;
	*con = value(TREE_OPERAND(t, c));
	*var = TREE_OPERAND(t, 1 - c);
	return !isTwo(*con); // x * 2 is x + x there
}
static tree
negate(location_t loc, tree type, tree a)
{ // -(x - y) -> y - x: 0, not -0, if they are equal
	tree s = strip(a);
	if (TREE_CODE(s) == MINUS_EXPR) {
		changed++;
		return build2_loc(loc, MINUS_EXPR, type, TREE_OPERAND(s, 1), TREE_OPERAND(s, 0));
	}
	if (TREE_CODE(s) == NEGATE_EXPR) {
		changed++;
		return TREE_OPERAND(s, 0);
	}
	return build1_loc(loc, NEGATE_EXPR, type, a);
}
// what concerns only the sign of a zero: x + 0 -> x, 0 - x -> -x, x < 0 ? -x : x -> abs
static bool
zero(tree t)
{
	return isConst(t) && real_zerop(value(t));
}
static bool
condition(tree c)
{
	return TREE_CODE(c) == COND_EXPR && TREE_OPERAND(c, 1) && TREE_OPERAND(c, 2) &&
		!VOID_TYPE_P(TREE_TYPE(TREE_OPERAND(c, 1))) && !VOID_TYPE_P(TREE_TYPE(TREE_OPERAND(c, 2))) &&
		!TREE_SIDE_EFFECTS(TREE_OPERAND(c, 0));
}
static tree
simple(tree t, int depth = 0)
{
	location_t loc = EXPR_LOCATION(t);
	tree type = TREE_TYPE(t);
	tree_code code = TREE_CODE(t);
	if (code == NEGATE_EXPR && condition(strip(TREE_OPERAND(t, 0)))) {
		tree c = strip(TREE_OPERAND(t, 0));
		changed++;
		return build3_loc(loc, COND_EXPR, type, TREE_OPERAND(c, 0),
			simple(build1_loc(loc, code, type, TREE_OPERAND(c, 1)), depth + 1),
			simple(build1_loc(loc, code, type, TREE_OPERAND(c, 2)), depth + 1));
	}
	if (code == PLUS_EXPR || code == MINUS_EXPR)
		for (int k = 1; k >= 0 && depth < 4; k--) { // a + (t ? b : c) -> t ? a + b : a + c
			tree c = strip(TREE_OPERAND(t, k)), other = TREE_OPERAND(t, 1 - k);
			if (!condition(c) || TREE_SIDE_EFFECTS(other))
				continue;
			tree arm[2];
			if (!depth)
				other = again(other);
			for (int i = 0; i < 2; i++) {
				tree x = TREE_OPERAND(c, i + 1), o = i ? unshare_expr(other) : other;
				tree n = k ? build2_loc(loc, code, type, o, x) : build2_loc(loc, code, type, x, o);
				arm[i] = isConst(o) && isConst(x) ? value(n) ? value(n) : n : simple(n, depth + 1);
			}
			changed++;
			return build3_loc(loc, COND_EXPR, type, TREE_OPERAND(c, 0), arm[0], arm[1]);
		}
	if (code == NEGATE_EXPR) {
		int before = changed;
		tree n = negate(loc, type, TREE_OPERAND(t, 0));
		return changed != before ? n : t;
	}
	if (code == PLUS_EXPR || code == MINUS_EXPR) {
		tree a = TREE_OPERAND(t, 0), b = TREE_OPERAND(t, 1);
		if (isConst(a) && isConst(b))
			return t;
		if (code == MINUS_EXPR && !TREE_SIDE_EFFECTS(a) && operand_equal_p(strip(a), strip(b), 0)) {
			changed++;
			return build_real(type, dconst0);
		}
		if (zero(b)) {
			changed++;
			return a;
		}
		if (zero(a)) {
			changed++;
			return code == PLUS_EXPR ? b : negate(loc, type, b);
		}
		return t;
	}
	tree c = TREE_OPERAND(t, 0), a = TREE_OPERAND(t, 1), b = TREE_OPERAND(t, 2);
	if (!a || !b)
		return t;
	while (CONVERT_EXPR_P(c) || TREE_CODE(c) == NON_LVALUE_EXPR || TREE_CODE(c) == CLEANUP_POINT_EXPR)
		c = TREE_OPERAND(c, 0);
	tree_code k = TREE_CODE(c);
	if ((k == EQ_EXPR || k == NE_EXPR) && operand_equal_p(strip(TREE_OPERAND(c, 0)), strip(a), 0) &&
		(operand_equal_p(strip(TREE_OPERAND(c, 1)), strip(b), 0) || zero(TREE_OPERAND(c, 1)) && zero(b)) &&
		!TREE_SIDE_EFFECTS(a) && !TREE_SIDE_EFFECTS(b)) {
		changed++;
		return k == EQ_EXPR ? b : a;
	} // x != 0 ? x : 0 -> x
	if (k != LT_EXPR && k != LE_EXPR && k != GT_EXPR && k != GE_EXPR)
		return t;
	tree x = TREE_OPERAND(c, 0);
	if (!zero(TREE_OPERAND(c, 1)) || TREE_SIDE_EFFECTS(x))
		return t;
	tree n = strip(b), p = strip(a);
	bool up = true;
	if (TREE_CODE(p) == NEGATE_EXPR) {
		std::swap(n, p);
		up = false;
	}
	if (TREE_CODE(n) != NEGATE_EXPR)
		return t;
	if (!operand_equal_p(strip(TREE_OPERAND(n, 0)), p, 0) || !operand_equal_p(strip(x), p, 0))
		return t;
	changed++;
	tree abs = build1_loc(loc, ABS_EXPR, type, p);
	return (k == GT_EXPR || k == GE_EXPR) == up ? abs : build1_loc(loc, NEGATE_EXPR, type, abs);
}
static tree
again(tree t)
{ // save_expr of the old compiler folds its operand once more
	tree p = strip(t);
	if (TREE_CODE(p) != MULT_EXPR || !SCALAR_FLOAT_TYPE_P(TREE_TYPE(p)))
		return t;
	int before = changed;
	tree n = combine(EXPR_LOCATION(p), MULT_EXPR, TREE_TYPE(p), TREE_OPERAND(p, 0), TREE_OPERAND(p, 1));
	return changed != before ? n : t;
}
static tree
combine(location_t loc, tree_code code, tree type, tree a, tree b, int depth, int whole)
{ // whole: bit 0, 1: operand a, b is not taken apart (the old compiler calculated it once for both arms of the
  // condition)
	if (isConst(a) && isConst(b)) {
		tree c = code == RDIV_EXPR ? quotient(type, value(a), value(b)) : const_binop(code, type, value(a), value(b));
		if (c && TREE_CODE(c) == REAL_CST)
			return c;
		return build2_loc(loc, code, type, a, b);
	}
	for (int side = 0; side < 2 && depth < 4; side++) {
		tree c = strip(side ? a : b), other = side ? b : a;
		if (TREE_CODE(c) == COND_EXPR && TREE_OPERAND(c, 1) && TREE_OPERAND(c, 2) &&
			!VOID_TYPE_P(TREE_TYPE(TREE_OPERAND(c, 1))) && !VOID_TYPE_P(TREE_TYPE(TREE_OPERAND(c, 2))) &&
			!TREE_SIDE_EFFECTS(other) && !TREE_SIDE_EFFECTS(TREE_OPERAND(c, 0))) {
			tree x = TREE_OPERAND(c, 1), y = TREE_OPERAND(c, 2);
			changed++;
			if (!isConst(other) && !DECL_P(strip(other))) {
				if (!(whole & (side ? 2 : 1)))
					other = again(other);
				whole |= side ? 2 : 1;
			}
			tree o2 = unshare_expr(other);
			return build3_loc(loc, COND_EXPR, type, TREE_OPERAND(c, 0),
				side ? combine(loc, code, type, x, other, depth + 1, whole)
					 : combine(loc, code, type, other, x, depth + 1, whole),
				side ? combine(loc, code, type, y, o2, depth + 1, whole)
					 : combine(loc, code, type, o2, y, depth + 1, whole));
		}
	}
	if (code == RDIV_EXPR) {
		if (isConst(a) && real_zerop(value(a)) && !TREE_SIDE_EFFECTS(b)) {
			changed++;
			return build_real(type, dconst0);
		}
		if (!isConst(b) || real_zerop(value(b)))
			return build2_loc(loc, code, type, a, b);
		tree r = const_binop(RDIV_EXPR, type, build_real(type, dconst1), value(b));
		if (!r || TREE_CODE(r) != REAL_CST)
			return build2_loc(loc, code, type, a, b);
		changed++;
		return combine(loc, MULT_EXPR, type, a, r, depth, whole);
	}
	if (isConst(a)) {
		std::swap(a, b);
		whole = (whole & 1) << 1 | whole >> 1;
	}
	if (isConst(b) && real_onep(value(b))) {
		changed++;
		return a;
	}
	if (isConst(b) && real_zerop(value(b)) && !TREE_SIDE_EFFECTS(a)) {
		changed++;
		return build_real(type, dconst0);
	}
	if (isConst(b) && real_minus_onep(value(b)))
		return negate(loc, type, a);
	if (isConst(b))
		b = value(b);
	if (isConst(b) && isTwo(b)) {
		if (!whole)
			a = again(a);
		return product(loc, type, a, b);
	} // x + x with x folded a second time
	tree var, con;
	if (!(whole & 1) && split(a, type, &var, &con)) {
		changed++;
		return product(loc, type, var, combine(loc, MULT_EXPR, type, con, b, depth, whole & 2));
	}
	if (!(whole & 2) && split(b, type, &var, &con)) {
		changed++;
		return product(loc, type, combine(loc, MULT_EXPR, type, a, con, depth, whole & 1), var);
	}
	if (list)
		for (int k = 0; k < 2; k++) {
			tree c = strip(k ? a : b), o = k ? b : a;
			if (TREE_CODE(c) == PLUS_EXPR && !isConst(o) &&
				((isConst(TREE_OPERAND(c, 1)) && real_onep(value(TREE_OPERAND(c, 1)))) ||
					(isConst(TREE_OPERAND(c, 0)) && real_onep(value(TREE_OPERAND(c, 0)))))) {
				expanded_location l = expand_location(loc);
				fprintf(stderr, "plus one: %s:%d\n", l.file, l.line);
			}
		}
	return product(loc, type, a, b);
}
#ifdef GTA_VCS
static void
order(tree t)
{
	if (TREE_CODE(t) == AGGR_INIT_EXPR) {
		int n = aggr_init_expr_nargs(t);
		if (n > 1 && !CALL_EXPR_REVERSE_ARGS(t))
			CALL_EXPR_ORDERED_ARGS(t) = 1;
	} else if (TREE_CODE(t) == CALL_EXPR && CALL_EXPR_FN(t) && call_expr_nargs(t) > 1 && !CALL_EXPR_REVERSE_ARGS(t))
		CALL_EXPR_ORDERED_ARGS(t) = 1;
}
#endif /* GTA_VCS */
static tree
visit(tree *p, int *subtrees, void *data)
{
	tree t = *p;
	if (TYPE_P(t)) {
		*subtrees = 0;
		return NULL_TREE;
	}
#ifdef GTA_VCS
	order(t);
#endif /* GTA_VCS */
	if ((TREE_CODE(t) == MULT_EXPR || TREE_CODE(t) == RDIV_EXPR) && SCALAR_FLOAT_TYPE_P(TREE_TYPE(t))) {
		hash_set<tree> *seen = (hash_set<tree> *)data;
		*subtrees = 0;
		if (seen->add(t))
			return NULL_TREE;
		cp_walk_tree(&TREE_OPERAND(t, 0), visit, data, NULL);
		cp_walk_tree(&TREE_OPERAND(t, 1), visit, data, NULL);
		int before = changed;
		tree n = combine(EXPR_LOCATION(t), TREE_CODE(t), TREE_TYPE(t), TREE_OPERAND(t, 0), TREE_OPERAND(t, 1));
		if (changed != before || TREE_CODE(n) == REAL_CST) {
			if (talk) {
				expanded_location l = expand_location(EXPR_LOCATION(t));
				fprintf(stderr, "fold %s:%d\n", l.file, l.line);
			}
			*p = n;
			if (EXPR_P(n))
				seen->add(n);
		}
	} else if (TREE_CODE(t) == COMPOUND_EXPR && TREE_CODE(TREE_OPERAND(t, 0)) == TARGET_EXPR &&
		(TREE_CODE(TREE_OPERAND(t, 1)) == MULT_EXPR || TREE_CODE(TREE_OPERAND(t, 1)) == RDIV_EXPR) && TREE_TYPE(t) &&
		SCALAR_FLOAT_TYPE_P(TREE_TYPE(t)) &&
		strip(TREE_OPERAND(TREE_OPERAND(t, 1), 1)) == TARGET_EXPR_SLOT(TREE_OPERAND(t, 0)) &&
		!((hash_set<tree> *)data)->add(t)) {
		*subtrees = 0;
		tree target = TREE_OPERAND(t, 0), op = TREE_OPERAND(t, 1), e = TARGET_EXPR_INITIAL(target),
			 v = TREE_OPERAND(op, 0);
		cp_walk_tree(&TARGET_EXPR_INITIAL(target), visit, data, NULL);
		e = strip(TARGET_EXPR_INITIAL(target));
		tree var, con, type = TREE_TYPE(t);
		// t * (v * C) -> (D = v, (t * C) * D), so that the call still comes before the product
		if (TREE_CODE(op) == MULT_EXPR && !TARGET_EXPR_CLEANUP(target) && split(e, type, &var, &con)) {
			TARGET_EXPR_INITIAL(target) = fold_convert(TREE_TYPE(TARGET_EXPR_SLOT(target)), var);
			TREE_OPERAND(t, 1) = product(
				EXPR_LOCATION(op), type, combine(EXPR_LOCATION(op), MULT_EXPR, type, v, con), TARGET_EXPR_SLOT(target));
			changed++;
		}
	} else if ((TREE_CODE(t) == NEGATE_EXPR || TREE_CODE(t) == PLUS_EXPR || TREE_CODE(t) == MINUS_EXPR ||
				   TREE_CODE(t) == COND_EXPR) &&
		TREE_TYPE(t) && SCALAR_FLOAT_TYPE_P(TREE_TYPE(t))) {
		hash_set<tree> *seen = (hash_set<tree> *)data;
		*subtrees = 0;
		if (seen->add(t))
			return NULL_TREE;
		for (int i = 0; i < TREE_OPERAND_LENGTH(t); i++)
			if (TREE_OPERAND(t, i))
				cp_walk_tree(&TREE_OPERAND(t, i), visit, data, NULL);
		tree n = simple(t);
		if (n != t) {
			*p = n;
			if (EXPR_P(n))
				seen->add(n);
		}
	} else if (EXPR_P(t) && ((hash_set<tree> *)data)->add(t))
		*subtrees = 0;
	return NULL_TREE;
}
// While a function is read the parser must not calculate 730.0f / 3.1f itself (its last bit is another one): as with
// -frounding-math it leaves it alone then
static void
begin(void *, void *)
{
	flag_rounding_math = 1;
}
static void
function(void *event, void *)
{
	flag_rounding_math = 0;
	tree f = (tree)event;
	if (TREE_CODE(f) != FUNCTION_DECL || !DECL_SAVED_TREE(f))
		return;
	hash_set<tree> seen;
	cp_walk_tree(&DECL_SAVED_TREE(f), visit, &seen, NULL);
}
static void
end(void *, void *)
{
	flag_rounding_math = 0;
}
int
plugin_init(plugin_name_args *info, plugin_gcc_version *version)
{
	if (!plugin_default_version_check(version, &gcc_version)) {
		fprintf(stderr, "foldplugin: built for another g++\n");
		return 1;
	}
	for (int i = 0; i < info->argc; i++)
		if (!strcmp(info->argv[i].key, "talk"))
			talk = true;
		else if (!strcmp(info->argv[i].key, "list"))
			list = true;
	register_callback(info->base_name, PLUGIN_PRE_GENERICIZE, function, NULL);
	register_callback(info->base_name, PLUGIN_START_PARSE_FUNCTION, begin, NULL);
	register_callback(info->base_name, PLUGIN_FINISH_PARSE_FUNCTION, end, NULL);
	return 0;
}
