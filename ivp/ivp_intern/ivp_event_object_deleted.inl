void IVP_Cluster_Manager::fire_event_object_deleted(IVP_Event_Object *event_obj)
{
    IVP_Object_Callback_Table *obj_table;
    IVP_Real_Object *ro = event_obj->real_object;
    obj_table = this->obj_callback_hash->find_table(ro);
    if ( obj_table != NULL ) {
	int i;
	for (i=obj_table->listeners.len()-1; i>=0; i--) {
	    IVP_Listener_Object *lis = obj_table->listeners.element_at(i);
	    lis->event_object_deleted(event_obj);
	    if (i>0 && !obj_callback_hash->find_table(ro)) break;	// object deleted
	}
    }
}
