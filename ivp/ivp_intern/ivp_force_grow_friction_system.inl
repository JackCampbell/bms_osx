void IVP_Real_Object::force_grow_friction_system() {
    get_all_near_mindists();
    physical_core->grow_friction_system();
}
