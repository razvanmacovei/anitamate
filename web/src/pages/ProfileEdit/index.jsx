import { useRoute } from 'preact-iso';
import { ProfilesPage } from '../../ui/profiles/ProfilesPage.jsx';

// /profiles/:id and /profiles/new: the editor as its own page, one centred column.
export function ProfileEdit() {
  const { params } = useRoute();
  return <ProfilesPage editorId={params.id} />;
}
