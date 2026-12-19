import QtQuick
import QtQuick.Controls

PortraitGridItem {
	id: institution_portrait
	portrait_identifier: institution !== null ? institution.portrait.identifier : "no_character"
	
	property var institution_type: null
	readonly property var institution: institution_type !== null && domain_government.institutions.length > 0 ? domain_government.get_institution(institution_type) : null
	
	onClicked: {
		if (domain_government.get_appointable_institutions_qvariant_list(institution_type).length > 0) {
			institution_choice_dialog.institution_type = institution_type
			institution_choice_dialog.open()
		} else {
			metternich.defines.error_sound.play()
		}
	}
	
	onEntered: {
		if (institution !== null) {
			status_text = institution_type.slot_name + ": " + institution.name
			right_status_text = institution.get_modifier_qstring(domain, true)
		} else {
			status_text = institution_type.slot_name + " Slot"
			right_status_text = ""
		}
	}
	
	onExited: {
		status_text = ""
		right_status_text = ""
	}
}
