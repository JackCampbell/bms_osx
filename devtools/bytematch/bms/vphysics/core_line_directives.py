#!/usr/bin/env python3
"""Insert `#line` directives so ivp CORE sites carry retail's __LINE__ values.

Retail reports CORE as Error("IVP Failed at %s %d\\n", __FILE__, __LINE__) (retail_core.py lists
the sites); Valve's files have lines the fork lacks. Each entry below names a function header
(first source line of the definition, matched exactly after stripping) and the line delta that
maps our CORE line inside it onto retail's. A `#line <header line + delta>` goes right before
the header. Idempotent: skips headers that already follow a #line.

usage: core_line_directives.py <src_root>
"""
import sys, os

TABLE = {
    'ivp/ivp_collision/ivp_compact_ledge_solver.cxx': [
        ('IVP_DOUBLE IVP_Compact_Ledge_Solver::calc_qlen_KK(', 11)],
    'ivp/ivp_collision/ivp_mindist.cxx': [
        ('void IVP_Synapse_Real::print()', 2),
        ('void IVP_Mindist::init_mindist(', 3)],
    'ivp/ivp_collision/ivp_mindist_minimize.cxx': [
        ('IVP_MRC_TYPE IVP_Mindist_Minimize_Solver::minimize_PB(', 142)],
    'ivp/ivp_collision/ivp_mindist_recursive.cxx': [
        ('void IVP_Mindist_Recursive::do_impact()', 1)],
    'ivp/ivp_compact_builder/ivp_object_polygon_tetra.cxx': [
        ('int IVP_Tri_Edge::check_concavity(', -1)],
    'ivp/ivp_controller/ivp_actuator_spring.cxx': [
        ('void IVP_Actuator_Spring_Active::active_float_changed(', 2)],
    'ivp/ivp_intern/ivp_friction.cxx': [
        ('IVP_BOOL IVP_Synapse_Friction::is_same_as(', 82)],
    'ivp/ivp_intern/ivp_mindist_friction.cxx': [
        ('void IVP_Contact_Point::recalc_friction_s_vals()', 60)],
    'ivp/ivp_intern/ivp_object.cxx': [
        ('void IVP_Real_Object::set_new_surface_manager(', 42),
        ('void IVP_Real_Object::clear_internal_references()', 80)],
    'ivp/ivp_intern/ivp_physic_private.cxx': [
        ('IVP_BOOL IVP_Friction_System::dist_removed_update_pair_info(', 15)],
    'ivp/ivp_utility/ivu_linear.cxx': [
        ('IVP_ERROR_STRING IVP_U_Matrix::read_from_file(', 17)],
}

# ivu_linear.hxx: IVP_U_Point::byte_swap sits in a class body under #if; anchor on that #if.
HEADER_TABLE = {
    'ivp/ivp_utility/ivu_linear.hxx': [('#if defined(IVP_NO_DOUBLE)', 12)],
}


def apply(root, rel, entries):
    p = os.path.join(root, rel)
    raw = open(p, 'rb').read().decode('latin1')
    nl = '\r\n' if '\r\n' in raw else '\n'
    lines = raw.split(nl)
    out, n_orig, done = [], 0, set()
    for line in lines:
        if line.startswith('#line '):
            out.append(line)
            continue
        n_orig += 1
        s = line.strip()
        for head, delta in entries:
            if head not in done and s.startswith(head):
                done.add(head)
                if not (out and out[-1].startswith('#line')):
                    out.append('#line %d' % (n_orig + delta))
        out.append(line)
    missing = [h for h, _ in entries if h not in done]
    if missing:
        sys.exit('%s: not found: %s' % (rel, missing))
    open(p, 'wb').write(nl.join(out).encode('latin1'))


root = sys.argv[1]
for rel, entries in list(TABLE.items()) + list(HEADER_TABLE.items()):
    apply(root, rel, entries)
