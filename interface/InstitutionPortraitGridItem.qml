import QtQuick
import QtQuick.Controls

PortraitGridItem {
	id: institution_portrait
	portrait_identifier: appointed_institution ? (appointed_institution.portrait.identifier + "/grayscale") : (institution !== null ? institution.portrait.identifier : "no_character")
	
	property var institution_type: null
	readonly property var institution: institution_type !== null && domain_government.institutions.length > 0 ? domain_government.get_institution(institution_type) : null
	readonly property var appointed_institution: institution_type !== null && domain_government.appointed_ideas.length > 0 ? domain_government.get_appointed_idea_qobject(institution_type) : null //the check here is for the sake of property binding
	
	onClicked: {
		if (domain_government.get_appointable_institutions_qvariant_list(institution_type).length > 0) {
			institution_choice_dialog.institution_type = institution_type
			institution_choice_dialog.open()
		} else {
			metternich.defines.error_sound.play()
		}
	}
	
	onEntered: {
		if (appointed_institution !== null) {
			status_text = "Appointing " + appointed_institution.name + " as " + institution_type.slot_name
			right_status_text = appointed_institution.get_modifier_qstring(domain, true)
		} else if (institution !== null) {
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
