/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include "lexbor/style/html/interfaces/select_element.h"
#include "lexbor/html/interfaces/select_element.h"
#include "lexbor/style/style.h"


lxb_status_t
lxb_style_html_select_attr_append(lxb_dom_element_t *element,
                                  lxb_dom_attr_id_t name,
                                  const lxb_char_t *old_value, size_t old_len,
                                  const lxb_char_t *value, size_t value_len,
                                  lxb_ns_id_t ns)
{
    lxb_status_t status;

    if (element->node.ns == LXB_NS_HTML) {
        status = lxb_html_select_attr_steps_append(element, name,
                                                   old_value, old_len,
                                                   value, value_len, ns);
        if (status != LXB_STATUS_OK) {
            return status;
        }
    }

    return lxb_style_html_element_attr_append(element, name, old_value,
                                              old_len, value, value_len, ns);
}

lxb_status_t
lxb_style_html_select_attr_change(lxb_dom_element_t *element,
                                  lxb_dom_attr_id_t name,
                                  const lxb_char_t *old_value, size_t old_len,
                                  const lxb_char_t *value, size_t value_len,
                                  lxb_ns_id_t ns)
{
    lxb_status_t status;

    if (element->node.ns == LXB_NS_HTML) {
        status = lxb_html_select_attr_steps_change(element, name,
                                                   old_value, old_len,
                                                   value, value_len, ns);
        if (status != LXB_STATUS_OK) {
            return status;
        }
    }

    return lxb_style_html_element_attr_change(element, name, old_value,
                                              old_len, value, value_len, ns);
}

lxb_status_t
lxb_style_html_select_attr_remove(lxb_dom_element_t *element,
                                  lxb_dom_attr_id_t name,
                                  const lxb_char_t *old_value, size_t old_len,
                                  const lxb_char_t *value, size_t value_len,
                                  lxb_ns_id_t ns)
{
    lxb_status_t status;

    if (element->node.ns == LXB_NS_HTML) {
        status = lxb_html_select_attr_steps_remove(element, name,
                                                   old_value, old_len,
                                                   value, value_len, ns);
        if (status != LXB_STATUS_OK) {
            return status;
        }
    }

    return lxb_style_html_element_attr_remove(element, name, old_value,
                                              old_len, value, value_len, ns);
}
