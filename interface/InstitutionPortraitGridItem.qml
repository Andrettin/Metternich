import QtQuick
import QtQuick.Controls

PortraitGridItem {
	id: institution_portrait
	portrait_identifier: institution !== null ? institution.portrait.identifier : "no_character"
	
	property var institution_type: null
	readonly property var institution: institution_type !== null && domain_government.institutions.length > 0 ? domain_government.get_institution(institution_type) : null
	
	onClicked: {
		institution_appointment_dialog.institution_type = institution_type
		institution_appointment_dialog.open()
	}
	
	onEntered: {
		if (institution !== null) {
			status_text = institution_type.name + ": " + institution.name
			right_status_text = institution.get_modifier_string(domain)
		} else {
			status_text = institution_type.name + " Slot"
			right_status_text = ""
		}
	}
	
	onExited: {
		status_text = ""
		right_status_text = ""
	}
}
