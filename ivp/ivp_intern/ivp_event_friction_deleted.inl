void IVP_Cluster_Manager::fire_event_friction_deleted(IVP_Real_Object *real_object, IVP_Event_Friction *event_friction)
{
    IVP_Collision_Callback_Table *obj_table;
    obj_table = this->collision_callback_hash->find_table(real_object);
    if ( obj_table != NULL ) {
	int i;
	for (i=obj_table->listeners.len()-1; i>=0; i--) {
	    IVP_Listener_Collision *lis = obj_table->listeners.element_at(i);
	    if (!(lis->get_enabled_callbacks() & IVP_LISTENER_COLLISION_CALLBACK_FRICTION)) continue;
	    lis->event_friction_deleted(event_friction);
	    if (i>0 && !collision_callback_hash->find_table(real_object)) break;	// object deleted
	}
    }
}
