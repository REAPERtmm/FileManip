#!/usr/bin/env bash
# Synchronise la colonne Status du GitHub Project avec l'état des issues du dépôt :
#   issue fermée                                  -> Done
#   issue ouverte avec au moins un blocage ouvert -> Backlog
#   issue ouverte sans blocage                    -> Ready
# Les issues déjà "In progress" / "In review" ne sont jamais déplacées vers Ready ou Backlog
# (sauf si elles sont fermées -> Done). Les issues absentes du Project y sont ajoutées.
# Variables : GH_TOKEN (PAT avec scopes project + repo), REPO (owner/nom), PROJECT_OWNER, PROJECT_NUMBER
set -euo pipefail
: "${GH_TOKEN:?}" "${REPO:?}" "${PROJECT_OWNER:?}" "${PROJECT_NUMBER:?}"
DRY_RUN="${DRY_RUN:-false}"

meta=$(gh api graphql -f owner="$PROJECT_OWNER" -F number="$PROJECT_NUMBER" -f query='
query($owner:String!,$number:Int!){
  repositoryOwner(login:$owner){ ... on ProjectV2Owner { projectV2(number:$number){
    id
    field: field(name:"Status"){ ... on ProjectV2SingleSelectField { id options{ id name } } }
  } } }
}')
project_id=$(jq -r '.data.repositoryOwner.projectV2.id' <<<"$meta")
field_id=$(jq -r '.data.repositoryOwner.projectV2.field.id' <<<"$meta")
opt() { jq -r --arg n "$1" '.data.repositoryOwner.projectV2.field.options[]|select(.name==$n)|.id' <<<"$meta"; }
OPT_BACKLOG=$(opt Backlog); OPT_READY=$(opt Ready); OPT_DONE=$(opt Done)
[ -n "$OPT_BACKLOG" ] && [ -n "$OPT_READY" ] && [ -n "$OPT_DONE" ] || { echo "Options Backlog/Ready/Done introuvables dans le champ Status" >&2; exit 1; }

# Éléments déjà dans le Project : numéro d'issue -> (item id, statut courant)
items=$(gh api graphql --paginate -f id="$project_id" -f query='
query($id:ID!,$endCursor:String){ node(id:$id){ ... on ProjectV2 { items(first:100, after:$endCursor){
  pageInfo{hasNextPage endCursor}
  nodes{ id content{ ... on Issue { number repository{nameWithOwner} } }
         status: fieldValueByName(name:"Status"){ ... on ProjectV2ItemFieldSingleSelectValue { name } } }
} } } }' | jq -s '[.[].data.node.items.nodes[]]')

gh api --paginate "repos/$REPO/issues?state=all&per_page=100" \
  --jq '.[]|select(.pull_request|not)|[.number,.state,.node_id]|@tsv' | while IFS=$'\t' read -r num state node; do
  item=$(jq -r --argjson n "$num" --arg r "$REPO" '[.[]|select(.content.number==$n and .content.repository.nameWithOwner==$r)][0].id // empty' <<<"$items")
  current=$(jq -r --argjson n "$num" --arg r "$REPO" '[.[]|select(.content.number==$n and .content.repository.nameWithOwner==$r)][0].status.name // empty' <<<"$items")
  if [ "$state" = "closed" ]; then target=$OPT_DONE; target_name=Done
  else
    blockers=$(gh api "repos/$REPO/issues/$num/dependencies/blocked_by" --jq '[.[]|select(.state=="open")]|length' 2>/dev/null || echo 0)
    if [ "$blockers" -gt 0 ]; then target=$OPT_BACKLOG; target_name=Backlog
    else
      case "$current" in "In progress"|"In review") continue ;; esac
      target=$OPT_READY; target_name=Ready
    fi
  fi
  [ "$current" = "$target_name" ] && continue
  echo "#$num : ${current:-<hors projet>} -> $target_name"
  [ "$DRY_RUN" = "true" ] && continue
  if [ -z "$item" ]; then
    item=$(gh api graphql -f project="$project_id" -f content="$node" -f query='
      mutation($project:ID!,$content:ID!){ addProjectV2ItemById(input:{projectId:$project,contentId:$content}){ item{ id } } }' \
      --jq '.data.addProjectV2ItemById.item.id')
  fi
  gh api graphql -f project="$project_id" -f item="$item" -f field="$field_id" -f opt="$target" -f query='
    mutation($project:ID!,$item:ID!,$field:ID!,$opt:String!){ updateProjectV2ItemFieldValue(input:{
      projectId:$project,itemId:$item,fieldId:$field,value:{singleSelectOptionId:$opt}}){ projectV2Item{ id } } }' >/dev/null
done
