import QtQuick
import QtQuick.Controls

PortraitGridItem {
	id: deity_portrait
	portrait_identifier: appointed_deity ? (appointed_deity.portrait.identifier + "/grayscale") : (deity !== null ? deity.portrait.identifier : "no_character")
	
	property var deity_slot: null
	readonly property var deity: deity_slot !== null && domain_government.ideas.length > 0 ? domain_government.get_idea_qobject(deity_slot) : null
	readonly property var appointed_deity: deity_slot !== null && domain_government.appointed_ideas.length > 0 ? domain_government.get_appointed_idea_qobject(deity_slot) : null //the check here is for the sake of property binding
	
	onClicked: {
		if (domain_government.get_available_deities_qvariant_list(deity_slot).length > 0) {
			deity_choice_dialog.deity_slot = deity_slot
			deity_choice_dialog.open()
		} else {
			metternich.defines.error_sound.play()
		}
	}
	
	onEntered: {
		if (appointed_deity !== null) {
			status_text = "Appointing " + appointed_deity.get_cultural_name_qstring(metternich.game.player_domain.game_data.culture) + " as " + deity_slot.get_slot_name_qstring(metternich.game.player_domain)
			middle_right_status_text = appointed_deity.get_modifier_qstring(domain, true)
		} else if (deity !== null) {
			status_text = deity_slot.get_slot_name_qstring(metternich.game.player_domain) + ": " + deity.get_cultural_name_qstring(metternich.game.player_domain.game_data.culture)
			middle_right_status_text = deity.get_modifier_qstring(domain, true)
		} else {
			status_text = deity_slot.get_slot_name_qstring(metternich.game.player_domain) + " Slot"
			middle_right_status_text = ""
		}
	}
	
	onExited: {
		status_text = ""
		middle_right_status_text = ""
	}
}
